#define MI_MODULE_NAME "ai"

#include <dlfcn.h>
#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_aio_rwlock.h"
#include "AudioAecProcess.h"
#include "AudioAedProcess.h"
#include "AudioBfProcess.h"
#include "AudioProcess.h"
#include "AudioSRCProcess.h"
#include "AudioSslProcess.h"
#include "g726.h"
#include "mi_ai.h"
#include "mi_aio_internal.h"
#include "mi_sys.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "ai_ioctl.h"

extern int G711Encoder(short *pcm_buf, unsigned char *g711_buf, int num, int mode);
extern int IaaAec_Config(AEC_HANDLE handle, AudioAecConfig *aec_config);
extern int IaaAec_Free(AEC_HANDLE handle);
extern unsigned int IaaAec_GetBufferSize(void);
extern AEC_HANDLE IaaAec_Init(char *working_buffer_address, AudioAecInit *aec_init);
extern int IaaAec_Run(AEC_HANDLE handle, short *pss_audio_near_end, short *pss_audio_far_end);
extern unsigned int IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr_config, AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, void *vad_config, void *dr_config, AudioAgcConfig *agc_config);
extern void IaaApc_Free(APC_HANDLE handle);
extern unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *buffer_config);
extern APC_HANDLE IaaApc_Init(char *const working_buffer_address, AudioProcessInit *audio_process_init, AudioApcBufferConfig *buffer_config);
extern int IaaApc_Run(APC_HANDLE handle, short *pss_audio_in);
extern BF_HANDLE IaaBf_Config(BF_HANDLE handle, AudioBfConfig *bf_config);
extern int IaaBf_Free(BF_HANDLE handle);
extern unsigned int IaaBf_GetBufferSize(void);
extern int IaaBf_Get_Config(BF_HANDLE handle, AudioBfConfig *bf_config);
extern BF_HANDLE IaaBf_Init(char *working_buffer, AudioBfInit *bf_init);
extern int IaaBf_Run(BF_HANDLE handle, short *microphone_input, int *steering_angle);
extern unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode);
extern SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct);
extern int IaaSrc_Release(SRC_HANDLE handle);
extern int IaaSrc_Run(SRC_HANDLE handle, short *audioInput, short *audioOutput, int point_number);
extern SSL_HANDLE IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config);
extern int IaaSsl_Free(SSL_HANDLE handle);
extern unsigned int IaaSsl_GetBufferSize(void);
extern int IaaSsl_Get_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config);
extern int IaaSsl_Get_Direction(SSL_HANDLE handle);
extern SSL_HANDLE IaaSsl_Init(char *working_buffer, AudioSslInit *ssl_init);
extern SSL_HANDLE IaaSsl_Reset(SSL_HANDLE handle, AudioSslInit *ssl_init);
extern int IaaSsl_Run(SSL_HANDLE handle, short *microphone_input);
extern MI_AED_RET MI_AED_GetLsdResult(MI_AED_HANDLE handle);
extern MI_AED_RET MI_AED_GetResult(MI_AED_HANDLE handle);
extern MI_AED_HANDLE MI_AED_Init(AedParams *aed_params, int *point_number);
extern MI_AED_RET MI_AED_Run(MI_AED_HANDLE handle, short *audio_input);
extern MI_AED_RET MI_AED_RunLsd(MI_AED_HANDLE handle, short *audio_input, int agc_gain);
extern MI_AED_RET MI_AED_SetLsdThreshold(MI_AED_HANDLE handle, int threshold_db);
extern MI_AED_RET MI_AED_SetOperatingPoint(MI_AED_HANDLE handle, int operating_point);
extern MI_AED_RET MI_AED_SetSensitivity(MI_AED_HANDLE handle, AedSensitivity sensitivity);
extern MI_AED_RET MI_AED_SetVadThreshold(MI_AED_HANDLE handle, int threshold_db);
extern MI_AED_RET MI_AED_Uninit(MI_AED_HANDLE handle);
extern int g726_encode(stG726State_t *s, unsigned char *g726_data, const short *amp, int len);
extern stG726State_t *g726_init(stG726State_t *s, int bit_rate);

typedef struct _MI_AI_QueueInfo_s
{
    MI_S32 s32Front;
    MI_S32 s32Rear;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U8 *pu8Buff;
} _MI_AI_QueueInfo_t;

typedef struct _MI_AI_ChanInfoUsr_s
{
    MI_BOOL bChanEnable;
    MI_BOOL bPortEnable;
    MI_S32 s32ChnId;
    MI_S32 s32OutputPortId;
    MI_S32 s32VolumeDb;
    MI_AUDIO_SaveFileInfo_t stSaveFileInfo;
    MI_SYS_BUF_HANDLE hBufHandle;
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    void *pVirbk;
    SRC_HANDLE hSrcHandleForVqeAiIn;
    void *pSrcWorkingBufForVqeAiIn;
    _MI_AI_QueueInfo_t stSrcQueueForVqeAiIn;
    SRC_HANDLE hSrcHandleForVqeAoIn;
    void *pSrcWorkingBufForVqeAoIn;
    _MI_AI_QueueInfo_t stSrcQueueForVqeAoIn;
    MI_BOOL bResampleEnableForVqe;
    SRC_HANDLE hSrcHandle;
    void *pSrcWorkingBuf;
    MI_BOOL bResampleEnable;
    MI_AUDIO_SampleRate_e eOutResampleRate;
    MI_BOOL bVqeEnable;
    MI_BOOL bVqeAttrSet;
    MI_AI_VqeConfig_t stAiVqeConfig;
    APC_HANDLE hApcHandle;
    void *pApcWorkingBuf;
    AEC_HANDLE hAecHandle;
    void *pAecWorkingBuf;
    MI_BOOL bAencAttrSet;
    MI_BOOL bAencEnable;
    MI_AI_AencConfig_t stAiAencConfig;
    MI_AED_HANDLE hAedHandle;
    MI_BOOL bAedAttrSet;
    MI_BOOL bAedEnable;
    MI_AI_AedConfig_t stAiAedConfig;
    MI_BOOL bAcousticEventDetected;
    MI_BOOL bLoudSoundDetected;
    MI_BOOL bSslInitAttrSet;
    MI_BOOL bSslConfigAttrSet;
    MI_BOOL bSslEnable;
    MI_AI_SslInitAttr_t stSslInitAttr;
    MI_AI_SslConfigAttr_t stSslConfigAttr;
    SSL_HANDLE hSslHandle;
    void *pSslWorkingBuf;
    MI_U32 u32SslFrameIndex;
    MI_S32 s32SslDoa;
    MI_BOOL bBfInitAttrSet;
    MI_BOOL bBfConfigAttrSet;
    MI_BOOL bBfEnable;
    MI_AI_BfInitAttr_t stBfInitAttr;
    MI_AI_BfConfigAttr_t stBfConfigAttr;
    BF_HANDLE hBfHandle;
    void *pBfWorkingBuf;
    MI_BOOL bSetBfDoa;
    MI_S32 s32BfDoa;
    _MI_AI_QueueInfo_t stSrcQueue;
    _MI_AI_QueueInfo_t stAecQueue;
    _MI_AI_QueueInfo_t stAecRefQueue;
    _MI_AI_QueueInfo_t stApcQuque;
    _MI_AI_QueueInfo_t stAencQueue;
    _MI_AI_QueueInfo_t stAedQueue;
    _MI_AI_QueueInfo_t stSslQueue;
    _MI_AI_QueueInfo_t stBfQueue;
    _MI_AI_QueueInfo_t stChnQueue;
    _MI_AI_QueueInfo_t stGarbageQueue;
    stG726State_t *hG726Handle;
    MI_U8 *pu8InputBuff;
    MI_U8 *pu8OutputBuff;
    MI_U8 *pu8ChnBuff;
    MI_U32 u32FileSize;
    FILE *filpAecAiInWr;
    FILE *filpAecAoInWr;
    FILE *filpVqeInWr;
    FILE *filpVqeOutWr;
    _MI_AIO_RwLock_t stChnBaseRwSem;
    _MI_AIO_RwLock_t stChnControlRwSem;
    _MI_AIO_RwLock_t stChnAlgorithmRwSem;
    MI_S32 s32ChnFd;
    MI_U32 u32Seq;
    MI_BOOL bMute;
} _MI_AI_ChanInfoUsr_t;

typedef struct _MI_AI_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AI_ChanInfoUsr_t astChanInfo[8];
    MI_U64 u64PhyBufAddr;
    MI_AUDIO_AecLibInfo_t stAecLibInfo;
    MI_AUDIO_VqeLibInfo_t stVqeLibInfo;
    MI_AUDIO_SrcLibInfo_t stSrcLibInfo;
    MI_AUDIO_G711LibInfo_t stG711LibInfo;
    MI_AUDIO_G726LibInfo_t stG726LibInfo;
    MI_AUDIO_AedLibInfo_t stAedLibInfo;
    MI_AUDIO_SslLibInfo_t stSslLibInfo;
    MI_AUDIO_BfLibInfo_t stBfLibInfo;
    _MI_AIO_RwLock_t stDevRwSem;
} _MI_AI_DevInfoUsr_t;

typedef enum MI_AI_DumpType_e
{
    MI_AI_DUMP_SRC,
    MI_AI_DUMP_AEC,
    MI_AI_DUMP_VQE,
    MI_AI_DUMP_RES,
    MI_AI_DUMP_ENC,
    MI_AI_DUMP_CHN,
    MI_AI_DUMP_AED,
    MI_AI_DUMP_SSL,
    MI_AI_DUMP_BF,
    MI_AI_DUMP_RES_FOR_VQE,
} MI_AI_DumpType;

static MI_U8 u8ChipDevNum;
static MI_BOOL bInitLock;
static const MI_U32 u32AiSrcPointNumber = 256;
static _MI_AI_DevInfoUsr_t _gastAiDevInfoUsr[6] = {
    {
        .astChanInfo = {
            [0] = {.s32ChnFd = -1},
            [1] = {.s32ChnFd = -1}
        }
    },
    {
        .AiDevId = 1,
        .astChanInfo = {
            [0] = {.s32ChnFd = -1},
            [1] = {.s32ChnFd = -1},
            [2] = {.s32ChnFd = -1},
            [3] = {.s32ChnFd = -1}
        }
    },
    {
        .AiDevId = 2,
        .astChanInfo = {
            {.s32ChnFd = -1},
            {.s32ChnFd = -1},
            {.s32ChnFd = -1},
            {.s32ChnFd = -1},
            {.s32ChnFd = -1},
            {.s32ChnFd = -1},
            {.s32ChnFd = -1},
            {.s32ChnFd = -1}
        }
    },
    {
        .AiDevId = 3,
        .astChanInfo = {
            [0] = {.s32ChnFd = -1},
            [1] = {.s32ChnFd = -1}
        }
    },
    {
        .AiDevId = 4,
        .astChanInfo = {
            [0] = {.s32ChnFd = -1},
            [1] = {.s32ChnFd = -1},
            [2] = {.s32ChnFd = -1},
            [3] = {.s32ChnFd = -1}
        }
    },
    {
        .AiDevId = 5,
        .astChanInfo = {
            [0] = {.s32ChnFd = -1},
            [1] = {.s32ChnFd = -1},
            [2] = {.s32ChnFd = -1},
            [3] = {.s32ChnFd = -1}
        }
    }
};
static FILE *_gastPcmData[8];
static FILE *_gastAecAiInData[8];
static FILE *_gastAecAoInData[8];
static FILE *_gastAecOutData[8];
static FILE *_gastVqeInData[8];
static FILE *_gastVqeOutData[8];
static FILE *_gastResInData[8];
static FILE *_gastResOutData[8];
static FILE *_gastEncInData[8];
static FILE *_gastEncOutData[8];
static FILE *_gastChnData[8];
static FILE *_gastAedData[8];
static FILE *_gastSslData[8];
static FILE *_gastBfInData[8];
static FILE *_gastBfOutData[8];
static FILE *_gastResInForAecAiInData[8];
static FILE *_gastResOutForAecAiInData[8];
static FILE *_gastResInForAecAoInData[8];
static FILE *_gastResOutForAecAoInData[8];

MI_MODULE_DEFINE()

static MI_BOOL MI_AI_USER_CHECK_DEV_ENABLE(void)
{
    MI_S32 s32DevIdIdx;

    for (s32DevIdIdx = 0; s32DevIdIdx <= 5; s32DevIdIdx++)
    {
        if (_gastAiDevInfoUsr[s32DevIdIdx].bDevEnable != 0 && _gastAiDevInfoUsr[s32DevIdIdx].bDevAttrSet != 0)
        {
            break;
        }
    }
    if (s32DevIdIdx == 6)
    {
        return 0;
    }
    DBG_WRN(976, "AiDevId[%d] is enable!!!", s32DevIdIdx);
    return 1;
}

static MI_U8 _MI_AI_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChipDevNum_t stGetChipDevNum;

    if (u8ChipDevNum == 0)
    {
        memset(&stGetChipDevNum, 0, 1);
        s32Ret = MI_SYSCALL(MI_AI_GET_DEV_NUM_OF_CHIP, &stGetChipDevNum);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(992, "Can not get AI dev num of this chip!!!\n");
            u8ChipDevNum = 0;
        }
        else
        {
            u8ChipDevNum = stGetChipDevNum.u8ChipDevNum;
        }
    }
    return u8ChipDevNum;
}

static FILE *__MI_AI_OpenFile(const char *const path, MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, const char *const tail, MI_AUDIO_SampleRate_e eWorkSampleRate)
{
    char tmpDumpFileName[512];
    char fileType[10];
    FILE *pFile = NULL;

    if (path == NULL || tail == NULL)
    {
        return NULL;
    }
    if (AiDevId < 0 || AiDevId > 5)
    {
        return NULL;
    }
    if (AiChn < 0 || AiChn > 7)
    {
        return NULL;
    }
    memset(tmpDumpFileName, 0, 512);
    if (strcmp("Src", tail) == 0 || strcmp("Aed", tail) == 0 || strcmp("ResInForAecAiIn", tail) == 0 || strcmp("ResInForAecAoIn", tail) == 0 || strcmp("Ssl", tail) == 0 || strcmp("ResOutForAecAiIn", tail) == 0 || strcmp("ResOutForAecAoIn", tail) == 0 || strcmp("AecAiIn", tail) == 0 || strcmp("AecAoIn", tail) == 0 || strcmp("AecOut", tail) == 0 || strcmp("BfIn", tail) == 0 || strcmp("BfOut", tail) == 0 || strcmp("VqeIn", tail) == 0 || strcmp("VqeOut", tail) == 0 || strcmp("ResIn", tail) == 0 || strcmp("ResOut", tail) == 0 || strcmp("EncIn", tail) == 0)
    {
        strncpy(&fileType[0], "pcm", 9);
    }
    snprintf(tmpDumpFileName, 511, "%s/MI_AI_Dev%dChn%d_%dK_%s.%s", path, AiDevId, AiChn, eWorkSampleRate / 1000, tail, fileType);
    pFile = fopen(tmpDumpFileName, "w+");
    if (pFile == NULL)
    {
        DBG_ERR(1062, "open file[%s] failed!!!\n", tmpDumpFileName);
    }
    return pFile;
}

static MI_S32 _MI_AI_OpenDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type, MI_AUDIO_SampleRate_e eInSampleRate, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;
    char *pEnvValue = NULL;

    MI_ASSERT("ai_api.c", 1077, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1077, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 1078, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1078, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    switch (type)
    {
        case MI_AI_DUMP_SRC:
            pEnvValue = getenv("MI_AI_DUMP_PCM_ENABLE");
            break;
        case MI_AI_DUMP_AEC:
            pEnvValue = getenv("MI_AI_DUMP_AEC_ENABLE");
            break;
        case MI_AI_DUMP_VQE:
            pEnvValue = getenv("MI_AI_DUMP_VQE_ENABLE");
            break;
        case MI_AI_DUMP_RES:
            pEnvValue = getenv("MI_AI_DUMP_RES_ENABLE");
            break;
        case MI_AI_DUMP_ENC:
            pEnvValue = getenv("MI_AI_DUMP_ENC_ENABLE");
            break;
        case MI_AI_DUMP_CHN:
            pEnvValue = getenv("MI_AI_DUMP_CHN_ENABLE");
            break;
        case MI_AI_DUMP_AED:
            pEnvValue = getenv("MI_AI_DUMP_AED_ENABLE");
            break;
        case MI_AI_DUMP_SSL:
            pEnvValue = getenv("MI_AI_DUMP_SSL_ENABLE");
            break;
        case MI_AI_DUMP_BF:
            pEnvValue = getenv("MI_AI_DUMP_BF_ENABLE");
            break;
        case MI_AI_DUMP_RES_FOR_VQE:
            pEnvValue = getenv("MI_AI_DUMP_RES_FOR_VQE_ENABLE");
            break;
        default:
            DBG_ERR(1145, "dump type error!!!\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (pEnvValue != NULL && (*pEnvValue) != 0 && atoi(pEnvValue) == 1)
    {
        pEnvValue = getenv("MI_AI_DUMP_PATH");
        if (pEnvValue != NULL && (*pEnvValue) != 0)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnIdx = 0;
                u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnIdx = AiChn;
                u32ChnCnt = AiChn + 1;
            }
            while (u32ChnIdx < u32ChnCnt)
            {
                switch (type)
                {
                    case MI_AI_DUMP_SRC:
                        _gastPcmData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "Src", eInSampleRate);
                        if (_gastPcmData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1181, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] Src \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_AEC:
                        _gastAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "AecAiIn", eInSampleRate);
                        _gastAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "AecAoIn", eInSampleRate);
                        _gastAecOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "AecOut", eInSampleRate);
                        if (_gastAecAiInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1196, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecAiIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastAecAoInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1201, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecAoIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastAecOutData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1206, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_VQE:
                        _gastVqeInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "VqeIn", eInSampleRate);
                        _gastVqeOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "VqeOut", eInSampleRate);
                        if (_gastVqeInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1219, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] VqeIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastVqeOutData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1224, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] VqeOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_RES:
                        _gastResInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResIn", eInSampleRate);
                        _gastResOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResOut", eOutSampleRate);
                        if (_gastResInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1238, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResOutData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1243, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_ENC:
                        _gastEncInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "EncIn", eInSampleRate);
                        if (_gastEncInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1258, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] EncIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_CHN:
                        _gastChnData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ChnOut", eInSampleRate);
                        if (_gastChnData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1275, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ChnOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_AED:
                        _gastAedData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "Aed", eInSampleRate);
                        if (_gastAedData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1286, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] Aed \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_SSL:
                        _gastSslData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "Ssl", eInSampleRate);
                        if (_gastSslData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1297, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] Ssl \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_BF:
                        _gastBfInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "BfIn", eInSampleRate);
                        _gastBfOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "BfOut", eInSampleRate);
                        if (_gastBfInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1311, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] BfIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastBfOutData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1316, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] BfOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    case MI_AI_DUMP_RES_FOR_VQE:
                        _gastResInForAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResInForAecAiIn", eInSampleRate);
                        _gastResOutForAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResOutForAecAiOut", eOutSampleRate);
                        _gastResInForAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResInForAecAoIn", eInSampleRate);
                        _gastResOutForAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResOutForAecAoOut", eOutSampleRate);
                        if (_gastResInForAecAiInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1337, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResInAiIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResOutForAecAiInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1342, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOutAiIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResInForAecAoInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1347, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResInAoIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResOutForAecAoInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1352, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOutAoIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        break;
                    default:
                        break;
                }
                u32ChnIdx++;
            }
        }
        else DBG_ERR(1362, "Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
    }
    return 0;
}

static MI_S32 _MI_AI_CloseDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type)
{
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;

    MI_ASSERT("ai_api.c", 1374, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1374, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 1375, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1375, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        u32ChnIdx = 0;
        u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        u32ChnIdx = AiChn;
        u32ChnCnt = AiChn + 1;
    }
    while (u32ChnIdx < u32ChnCnt)
    {
        switch (type)
        {
            case MI_AI_DUMP_SRC:
                if (_gastPcmData[u32ChnIdx] != NULL)
                {
                    fclose(_gastPcmData[u32ChnIdx]);
                    _gastPcmData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_AEC:
                if (_gastAecAiInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastAecAiInData[u32ChnIdx]);
                    _gastAecAiInData[u32ChnIdx] = NULL;
                }
                if (_gastAecAoInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastAecAoInData[u32ChnIdx]);
                    _gastAecAoInData[u32ChnIdx] = NULL;
                }
                if (_gastAecOutData[u32ChnIdx] != NULL)
                {
                    fclose(_gastAecOutData[u32ChnIdx]);
                    _gastAecOutData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_VQE:
                if (_gastVqeInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastVqeInData[u32ChnIdx]);
                    _gastVqeInData[u32ChnIdx] = NULL;
                }
                if (_gastVqeOutData[u32ChnIdx] != NULL)
                {
                    fclose(_gastVqeOutData[u32ChnIdx]);
                    _gastVqeOutData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_RES:
                if (_gastResInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastResInData[u32ChnIdx]);
                    _gastResInData[u32ChnIdx] = NULL;
                }
                if (_gastResOutData[u32ChnIdx] != NULL)
                {
                    fclose(_gastResOutData[u32ChnIdx]);
                    _gastResOutData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_ENC:
                if (_gastEncInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastEncInData[u32ChnIdx]);
                    _gastEncInData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_CHN:
                if (_gastChnData[u32ChnIdx] != NULL)
                {
                    fclose(_gastChnData[u32ChnIdx]);
                    _gastChnData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_AED:
                if (_gastAedData[u32ChnIdx] != NULL)
                {
                    fclose(_gastAedData[u32ChnIdx]);
                    _gastAedData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_SSL:
                if (_gastSslData[u32ChnIdx] != NULL)
                {
                    fclose(_gastSslData[u32ChnIdx]);
                    _gastSslData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_BF:
                if (_gastBfInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastBfInData[u32ChnIdx]);
                    _gastBfInData[u32ChnIdx] = NULL;
                }
                if (_gastBfOutData[u32ChnIdx] != NULL)
                {
                    fclose(_gastBfOutData[u32ChnIdx]);
                    _gastBfOutData[u32ChnIdx] = NULL;
                }
                break;
            case MI_AI_DUMP_RES_FOR_VQE:
                if (_gastResInForAecAiInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastResInForAecAiInData[u32ChnIdx]);
                    _gastResInForAecAiInData[u32ChnIdx] = NULL;
                }
                if (_gastResOutForAecAiInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastResOutForAecAiInData[u32ChnIdx]);
                    _gastResOutForAecAiInData[u32ChnIdx] = NULL;
                }
                break;
            default:
                DBG_ERR(1522, "dump type error!!!\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
        }
        u32ChnIdx++;
    }
    return 0;
}

static MI_S32 _MI_AI_QueueInit(_MI_AI_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
    MI_ASSERT("ai_api.c", 1534, pstQueue != NULL);
    if (s32Size <= 0)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstQueue->pu8Buff = CamOsMemAlloc(s32Size);
    MI_ASSERT("ai_api.c", 1542, pstQueue->pu8Buff != NULL);
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    pstQueue->s32Max = s32Size;
    return 0;
}

static MI_S32 _MI_AI_QueueClear(_MI_AI_QueueInfo_t *pstQueue)
{
    MI_ASSERT("ai_api.c", 1553, pstQueue != NULL);
    MI_ASSERT("ai_api.c", 1554, pstQueue->pu8Buff != NULL);
    memset(pstQueue->pu8Buff, 0, pstQueue->s32Max);
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    return 0;
}

static MI_S32 _MI_AI_QueueDeinit(_MI_AI_QueueInfo_t *pstQueue)
{
    MI_ASSERT("ai_api.c", 1565, pstQueue != NULL);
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

static MI_S32 _MI_AI_QueueInsert(_MI_AI_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp = 0;

    MI_ASSERT("ai_api.c", 1585, pstQueue != NULL);
    MI_ASSERT("ai_api.c", 1586, pstQueue->pu8Buff != NULL);
    MI_ASSERT("ai_api.c", 1587, pu8InputBuff != NULL);
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size + s32Size;
    if (pstQueue->s32Max < s32Tmp)
    {
        DBG_WRN(1597, "Queue has not enough space\n");
        DBG_WRN(1598, "Input Size:%d, Max Size:%d,Remain Size:%d\n", s32Size, pstQueue->s32Max, pstQueue->s32Max - pstQueue->s32Size);
        return MI_AI_ERR_NOBUF;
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

static MI_S32 _MI_AI_QueueDraw(_MI_AI_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp = 0;

    MI_ASSERT("ai_api.c", 1623, pstQueue != NULL);
    MI_ASSERT("ai_api.c", 1624, pstQueue->pu8Buff != NULL);
    MI_ASSERT("ai_api.c", 1625, pu8OutputBuff != NULL);
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size - s32Size;
    if (s32Tmp < 0)
    {
        DBG_WRN(1635, "Queue has not enough data\n");
        DBG_WRN(1636, "Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
        return MI_AI_ERR_BUF_EMPTY;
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

static SrcConversionMode _MI_AI_GetSrcConvertMode(MI_AUDIO_SampleRate_e eInResampleRate, MI_AUDIO_SampleRate_e eOutSamplerate)
{
    MI_ASSERT("ai_api.c", 1662, !(eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    MI_ASSERT("ai_api.c", 1663, !(eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000));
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
            DBG_ERR(1682, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
            DBG_ERR(1701, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
            DBG_ERR(1720, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
            DBG_ERR(1739, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
        default:
            DBG_ERR(1746, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
out:
            return MI_AI_ERR_ILLEGAL_PARAM;
    }
}

static MI_S32 _MI_AI_ReSmpInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    SRCStructProcess stSrcStruct;
    MI_AUDIO_SampleRate_e eInSampleRate;
    MI_U16 u16ChanlNum;
    MI_U32 u32SrcUnit;
    MI_U32 u32SrcBufSize = 0;

    MI_ASSERT("ai_api.c", 1761, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1761, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 1762, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1762, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 1763, !(eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eInSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    MI_ASSERT("ai_api.c", 1772, !(eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u16ChanlNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u16ChanlNum = 2;
            break;
        default:
            u16ChanlNum = 0;
            DBG_ERR(1773, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        u16ChanlNum = 1;
    }
    u32SrcUnit = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
    stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
    stSrcStruct.channel = u16ChanlNum;
    stSrcStruct.mode = _MI_AI_GetSrcConvertMode(eInSampleRate, eOutSampleRate);
    MI_ASSERT("ai_api.c", 1784, stSrcStruct.mode != MI_AI_ERR_ILLEGAL_PARAM);
    u32SrcUnit = 256;
    stSrcStruct.point_number = u32SrcUnit;
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL)
    {
        DBG_ERR(1799, "IaaSrc_GetBufferSize function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    u32SrcBufSize = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize(stSrcStruct.mode);
    if (u32SrcBufSize == 0)
    {
        DBG_ERR(1810, "src buffer size is zero!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Src buffer size:%d.\n", __FUNCTION__, 1813, u32SrcBufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf == NULL)
    {
        DBG_ERR(1818, "Malloc IaaSrc_GetBufferSize failed.\n");
        return MI_AI_ERR_NOMEM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init == NULL)
    {
        DBG_ERR(1825, "IaaSrc_Init function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf, &stSrcStruct);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle == NULL)
    {
        DBG_ERR(1840, "_MI_AI_ReSmpInit Fail !!!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_SrcInitForVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    SRCStructProcess stSrcStruct;
    MI_AUDIO_SampleRate_e eInSampleRate;
    MI_U16 u16ChanlNum;
    MI_U32 u32SrcUnit;
    MI_U32 u32SrcBufSize = 0;

    MI_ASSERT("ai_api.c", 1857, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1857, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 1858, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1858, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    MI_ASSERT("ai_api.c", 1862, !(eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    MI_ASSERT("ai_api.c", 1863, !(eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u16ChanlNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u16ChanlNum = 2;
            break;
        default:
            u16ChanlNum = 0;
            DBG_ERR(1865, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    u32SrcUnit = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
    stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
    stSrcStruct.channel = u16ChanlNum;
    stSrcStruct.mode = _MI_AI_GetSrcConvertMode(eInSampleRate, eOutSampleRate);
    MI_ASSERT("ai_api.c", 1870, stSrcStruct.mode != MI_AI_ERR_ILLEGAL_PARAM);
    u32SrcUnit = 256;
    stSrcStruct.point_number = u32SrcUnit;
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL)
    {
        DBG_ERR(1879, "Dev%d Chn%d IaaSrc_GetBufferSize function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    u32SrcBufSize = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize(stSrcStruct.mode);
    if (u32SrcBufSize == 0)
    {
        DBG_ERR(1889, "Dev%d Chn%d src buffer size is zero!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Dev%d Chn%d Src buffer size:%d.\n", __FUNCTION__, 1892, AiDevId, AiChn, u32SrcBufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn == NULL)
    {
        DBG_ERR(1898, "Dev%d Chn%d Malloc IaaSrc_GetBufferSize failed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn == NULL)
    {
        DBG_ERR(1905, "Dev%d Chn%d Malloc IaaSrc_GetBufferSize failed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init == NULL)
    {
        DBG_ERR(1913, "Dev%d Chn%d IaaSrc_Init function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn, &stSrcStruct);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn == NULL)
    {
        DBG_ERR(1928, "Dev%d Chn%d IaaSrc_Init Fail !!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn, &stSrcStruct);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn == NULL)
    {
        DBG_ERR(1942, "Dev%d Chn%d IaaSrc_Init Fail !!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_SrcDeinitForVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 1954, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1954, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 1955, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1955, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn != NULL)
    {
        if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL)
        {
            DBG_ERR(1963, "Dev%d Chn%d IaaSrc_Release function pointer is NULL!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_NULL_PTR;
        }
        _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn != NULL)
    {
        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn != NULL)
    {
        if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL)
        {
            DBG_ERR(1987, "Dev%d Chn%d IaaSrc_Release function pointer is NULL!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_NULL_PTR;
        }
        _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn != NULL)
    {
        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn = NULL;
    }
    return s32Ret;
}

MI_S32 _MI_AI_G726Init(MI_AUDIO_DEV AiDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate)
{
    MI_ASSERT("ai_api.c", 2011, pstG726Info != NULL);
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_init == NULL)
    {
        DBG_ERR(2016, "g726_init function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_init(pstG726Info, s32BitRate);
    return 0;
}

static MI_S32 _MI_AI_AencInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_AencConfig_t stAiAencConfig;
    stG726State_t *pstG726Info = NULL;

    stAiAencConfig = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAencConfig;
    if (stAiAencConfig.eAencType == E_MI_AUDIO_AENC_TYPE_G726)
    {
        pstG726Info = CamOsMemAlloc(76);
        MI_ASSERT("ai_api.c", 2038, pstG726Info != NULL);
        memset(pstG726Info, 0, sizeof(stG726State_t));
        switch (stAiAencConfig.stAencG726Cfg.eG726Mode)
        {
            case E_MI_AUDIO_G726_MODE_16:
                _MI_AI_G726Init(AiDevId, pstG726Info, 16000);
                if (_MI_PRINT_GetDebugLevel("ai") > 4)
                {
                    printf("\033[1;32m[MI INFO]:%s[%d]: ", __FUNCTION__, 2046);
                    printf("_MI_AI_G726Init 16k\n");
                    printf("\033[0m");
                    break;
                }
                break;
            case E_MI_AUDIO_G726_MODE_24:
                _MI_AI_G726Init(AiDevId, pstG726Info, 24000);
                if (_MI_PRINT_GetDebugLevel("ai") > 4)
                {
                    printf("\033[1;32m[MI INFO]:%s[%d]: ", __FUNCTION__, 2050);
                    printf("_MI_AI_G726Init 24k\n");
                    printf("\033[0m");
                    break;
                }
                break;
            case E_MI_AUDIO_G726_MODE_32:
                _MI_AI_G726Init(AiDevId, pstG726Info, 32000);
                if (_MI_PRINT_GetDebugLevel("ai") > 4)
                {
                    printf("\033[1;32m[MI INFO]:%s[%d]: ", __FUNCTION__, 2054);
                    printf("_MI_AI_G726Init 32k\n");
                    printf("\033[0m");
                    break;
                }
                break;
            case E_MI_AUDIO_G726_MODE_40:
                _MI_AI_G726Init(AiDevId, pstG726Info, 40000);
                if (_MI_PRINT_GetDebugLevel("ai") > 4)
                {
                    printf("\033[1;32m[MI INFO]:%s[%d]: ", __FUNCTION__, 2058);
                    printf("_MI_AI_G726Init 40k\n");
                    printf("\033[0m");
                    break;
                }
                break;
            default:
                DBG_ERR(2061, "G726 Mode is not find:%d\n", stAiAencConfig.stAencG726Cfg.eG726Mode);
                CamOsMemRelease(pstG726Info);
                return MI_AI_ERR_AENC_ERR;
        }
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hG726Handle = pstG726Info;
    return s32Ret;
}

static MI_S32 _MI_AI_ApcInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioProcessInit stApstruct;
    AudioApcBufferConfig stApcBufCfg;
    MI_U32 u32BufSize;
    MI_AUDIO_SampleRate_e eSampleRate;

    MI_ASSERT("ai_api.c", 2082, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2082, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2083, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2083, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 2084, pstVqeConfig != NULL);
    eSampleRate = pstVqeConfig->s32WorkSampleRate;
    MI_ASSERT("ai_api.c", 2087, !(eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000)
    {
        DBG_ERR(2091, "Dev%d Chn%d Vqe not support 32K!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    stApstruct.point_number = 128;
    stApstruct.channel = pstVqeConfig->u32ChnNum;
    switch (eSampleRate)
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
            DBG_ERR(2098, "eIaaSampleRate is illegal %d\n", eSampleRate);
            break;
    }
    stApcBufCfg.agc_enable = 1;
    stApcBufCfg.anr_enable = 1;
    stApcBufCfg.dr_enable = 0;
    stApcBufCfg.eq_enable = 1;
    stApcBufCfg.vad_enable = 0;
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL)
    {
        DBG_ERR(2109, "Dev%d Chn%d IaaApc_GetBufferSize function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    u32BufSize = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize(&stApcBufCfg);
    if (u32BufSize == 0)
    {
        DBG_ERR(2119, "Dev%d Chn%d Apc buf size is zero!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Dev%d Chn%d Vqe buffer size:%d.\n", __FUNCTION__, 2122, AiDevId, AiChn, u32BufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf = CamOsMemAlloc(u32BufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf == NULL)
    {
        DBG_ERR(2127, "Dev%d Chn%d Malloc IaaApc_GetBuffer failed\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init == NULL)
    {
        DBG_ERR(2134, "Dev%d Chn%d IaaApc_Init function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf, &stApstruct, &stApcBufCfg);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL)
    {
        DBG_ERR(2150, "Dev%d Chn%d IaaApc_Init FAIL !!!!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_ApcConfig(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioAnrConfig stAnrInfo;
    AudioAnrConfig *pstAnrInfo = NULL;
    AudioEqConfig stEqInfo;
    AudioEqConfig *pstEqInfo = NULL;
    AudioHpfConfig stHpfInfo;
    AudioHpfConfig *pstHpfInfo = NULL;
    AudioAgcConfig stAgcInfo;
    AudioAgcConfig *pstAgcInfo = NULL;

    MI_ASSERT("ai_api.c", 2168, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2168, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2169, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2169, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 2170, pstVqeConfig != NULL);
    if (pstVqeConfig->bAnrOpen == 1)
    {
        memset(&stAnrInfo, 0, sizeof(AudioAnrConfig));
        stAnrInfo.anr_enable = pstVqeConfig->bAnrOpen;
        stAnrInfo.user_mode = pstVqeConfig->stAnrCfg.eMode;
        switch (pstVqeConfig->stAnrCfg.eNrSpeed)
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
                DBG_ERR(2178, "eIaaNrSpeed is illegal %d\n", pstVqeConfig->stAnrCfg.eNrSpeed);
                break;
        }
        stAnrInfo.anr_intensity = pstVqeConfig->stAnrCfg.u32NrIntensity;
        stAnrInfo.anr_smooth_level = pstVqeConfig->stAnrCfg.u32NrSmoothLevel;
        pstAnrInfo = &stAnrInfo;
    }
    if (pstVqeConfig->bEqOpen == 1)
    {
        memset(&stEqInfo, 0, sizeof(AudioEqConfig));
        stEqInfo.eq_enable = pstVqeConfig->bEqOpen;
        stEqInfo.user_mode = pstVqeConfig->stEqCfg.eMode;
        memcpy(stEqInfo.eq_gain_db, pstVqeConfig->stEqCfg.s16EqGainDb, 258);
        pstEqInfo = &stEqInfo;
    }
    if (pstVqeConfig->bHpfOpen == 1)
    {
        memset(&stHpfInfo, 0, sizeof(AudioHpfConfig));
        stHpfInfo.hpf_enable = pstVqeConfig->bHpfOpen;
        stHpfInfo.user_mode = pstVqeConfig->stHpfCfg.eMode;
        switch (pstVqeConfig->stHpfCfg.eHpfFreq)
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
                DBG_ERR(2200, "eHpfFreq is illegal = %d \n", pstVqeConfig->stHpfCfg.eHpfFreq);
                break;
        }
        pstHpfInfo = &stHpfInfo;
    }
    if (pstVqeConfig->bAgcOpen == 1)
    {
        memset(&stAgcInfo, 0, sizeof(AudioAgcConfig));
        stAgcInfo.agc_enable = pstVqeConfig->bAgcOpen;
        stAgcInfo.user_mode = pstVqeConfig->stAgcCfg.eMode;
        stAgcInfo.attack_time = pstVqeConfig->stAgcCfg.u32AttackTime;
        stAgcInfo.release_time = pstVqeConfig->stAgcCfg.u32ReleaseTime;
        memcpy(stAgcInfo.compression_ratio_input, pstVqeConfig->stAgcCfg.s16Compression_ratio_input, 10);
        memcpy(stAgcInfo.compression_ratio_output, pstVqeConfig->stAgcCfg.s16Compression_ratio_output, 10);
        stAgcInfo.drop_gain_max = pstVqeConfig->stAgcCfg.u32DropGainMax;
        stAgcInfo.gain_info.gain_init = pstVqeConfig->stAgcCfg.stAgcGainInfo.s32GainInit;
        stAgcInfo.gain_info.gain_max = pstVqeConfig->stAgcCfg.stAgcGainInfo.s32GainMax;
        stAgcInfo.gain_info.gain_min = pstVqeConfig->stAgcCfg.stAgcGainInfo.s32GainMin;
        stAgcInfo.noise_gate_attenuation_db = pstVqeConfig->stAgcCfg.u32NoiseGateAttenuationDb;
        stAgcInfo.noise_gate_db = pstVqeConfig->stAgcCfg.s32NoiseGateDb;
        stAgcInfo.target_level_db = pstVqeConfig->stAgcCfg.s32TargetLevelDb;
        pstAgcInfo = &stAgcInfo;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL)
    {
        DBG_ERR(2238, "Dev%d Chn%d hApcHandle is NULL!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config == NULL)
    {
        DBG_ERR(2245, "Dev%d Chn%d IaaApc_Config function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    s32Ret = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle, pstAnrInfo, pstEqInfo, pstHpfInfo, NULL, NULL, pstAgcInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2256, "Dev%d Chn%d IaaApc_config FAIL !!!!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL)
    {
        DBG_ERR(2262, "Dev%d Chn%d hApcHandle is NULL!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_ApcDeinit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 2273, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2273, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2274, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2274, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle != NULL)
    {
        if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free == NULL)
        {
            DBG_ERR(2281, "Dev%d Chn%d IaaApc_Free function pointer is NULL!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_NULL_PTR;
        }
        _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf != NULL)
    {
        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf = NULL;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_AedInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AED_RET ret;
    MI_AED_HANDLE hAedHandle;
    MI_AUDIO_SampleRate_e eSampleRate;
    MI_S32 s32PointLength = 0;
    MI_S32 s32OperatingPoint;
    AedParams stAedparams;
    MI_AI_AedConfig_t stAiAedConfig = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAedConfig;
    AedSensitivity eSensitivity;
    MI_S32 s32VadThresholdDb;
    MI_S32 s32LsdThresholdDb;

    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_8000)
    {
        s32PointLength = 256;
    }
    else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_16000)
    {
        s32PointLength = 512;
    }
    else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000)
    {
        s32PointLength = 1024;
    }
    else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        s32PointLength = 1536;
    }
    stAedparams.channel = 1;
    stAedparams.sample_rate = eSampleRate;
    stAedparams.enable_nr = stAiAedConfig.bEnableNr;
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init == NULL)
    {
        DBG_ERR(2341, "MI_AED_Init function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    hAedHandle = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init(&stAedparams, &s32PointLength);
    if (hAedHandle == NULL)
    {
        DBG_ERR(2351, "MI_AED_Init FAIL !!!!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_AED_ERR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAedHandle = hAedHandle;
    eSensitivity = stAiAedConfig.eSensitivity;
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity == NULL)
    {
        DBG_ERR(2361, "MI_AED_SetSensitivity function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity(hAedHandle, eSensitivity);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2371, "MI_AED_SetSensitivity FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    s32OperatingPoint = stAiAedConfig.s32OperatingPoint;
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint == NULL)
    {
        DBG_ERR(2379, "MI_AED_SetOperatingPoint function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint(hAedHandle, s32OperatingPoint);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2389, "MI_AED_SetOperatingPoint FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    s32VadThresholdDb = stAiAedConfig.s32VadThresholdDb;
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold == NULL)
    {
        DBG_ERR(2397, "MI_AED_SetVadThreshold function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold(hAedHandle, s32VadThresholdDb);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2407, "MI_AED_SetVadThreshold FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    s32LsdThresholdDb = stAiAedConfig.s32LsdThresholdDb;
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold == NULL)
    {
        DBG_ERR(2415, "MI_AED_SetLsdThreshold function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold(hAedHandle, s32LsdThresholdDb);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2425, "MI_AED_SetLsdThreshold FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_AecInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioAecInit stAecInit;
    MI_AUDIO_SampleRate_e eSampleRate;
    MI_U32 u32AecBufSize = 0;
    MI_U32 u32ChnNum = 0;

    MI_ASSERT("ai_api.c", 2441, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2441, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2442, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2442, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 2443, pstVqeConfig != NULL);
    eSampleRate = pstVqeConfig->s32WorkSampleRate;
    MI_ASSERT("ai_api.c", 2446, !(eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    if (eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000)
    {
        DBG_ERR(2449, "Dev%d Chn%d Aec only support 8/16K!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2453, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    stAecInit.point_number = 128;
    stAecInit.farend_channel = u32ChnNum;
    stAecInit.nearend_channel = u32ChnNum;
    switch (eSampleRate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            stAecInit.sample_rate = IAA_AEC_SAMPLE_RATE_8000;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            stAecInit.sample_rate = IAA_AEC_SAMPLE_RATE_16000;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            stAecInit.sample_rate = 48000;
            break;
        default:
            DBG_ERR(2458, "eIaaSampleRate is illegal %d\n", eSampleRate);
            break;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize == NULL)
    {
        DBG_ERR(2464, "Dev%d Chn%d IaaAec_GetBufferSize function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    u32AecBufSize = _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize();
    if (u32AecBufSize == 0)
    {
        DBG_ERR(2474, "Dev%d Chn%d Aec buf size is zero!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Dev%d Chn%d Aec buffer size:%d.\n", __FUNCTION__, 2477, AiDevId, AiChn, u32AecBufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf = CamOsMemAlloc(u32AecBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf == NULL)
    {
        DBG_ERR(2482, "Dev%d Chn%d Malloc IaaAec_GetBuffer failed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init == NULL)
    {
        DBG_ERR(2489, "Dev%d Chn%d IaaAec_Init function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle = _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf, &stAecInit);
    return s32Ret;
}

static MI_S32 _MI_AI_AecConfig(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioAecConfig stAecConfig;

    MI_ASSERT("ai_api.c", 2509, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2509, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2510, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2510, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 2511, pstVqeConfig != NULL);
    stAecConfig.comfort_noise_enable = pstVqeConfig->stAecCfg.bComfortNoiseEnable;
    stAecConfig.delay_sample = pstVqeConfig->stAecCfg.s16DelaySample;
    memcpy(stAecConfig.suppression_mode_freq, pstVqeConfig->stAecCfg.u32AecSupfreq, 24);
    memcpy(stAecConfig.suppression_mode_intensity, pstVqeConfig->stAecCfg.u32AecSupIntensity, 28);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle == NULL)
    {
        DBG_ERR(2525, "Dev%d Chn%d IaaAec_Init FAIL !!!!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config == NULL)
    {
        DBG_ERR(2532, "Dev%d Chn%d IaaAec_Config function pointer is NULL!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    s32Ret = _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle, &stAecConfig);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2542, "Dev%d Chn%d IaaAec_Config FAIL !!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_AecDeinit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 2553, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2553, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2554, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2554, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle != NULL)
    {
        if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free == NULL)
        {
            DBG_ERR(2561, "Dev%d Chn%d IaaAec_Free function pointer is NULL!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_NULL_PTR;
        }
        _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf != NULL)
    {
        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf = NULL;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_SslInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BufferSize;
    AudioSslInit stAudioSslInit;
    AudioSslConfig stAudioSslConfig;
    SSL_HANDLE handle;
    MI_AUDIO_SampleRate_e eSampleRate;

    MI_ASSERT("ai_api.c", 2589, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2589, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2590, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2590, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_GetBufferSize == NULL)
    {
        DBG_ERR(2602, "IaaSsl_GetBufferSize function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    u32BufferSize = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_GetBufferSize();
    if (u32BufferSize == 0)
    {
        DBG_ERR(2615, "Ssl buffer size is zero!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Ssl buffer size is %d.\n", __FUNCTION__, 2618, u32BufferSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf = CamOsMemAlloc(u32BufferSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf == NULL)
    {
        DBG_ERR(2623, "Malloc IaaSsl_GetBufferSize failed\n");
        return MI_AI_ERR_NOMEM;
    }
    memset(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf, 0, u32BufferSize);
    memset(&stAudioSslInit, 0, sizeof(AudioSslInit));
    memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Init == NULL)
    {
        DBG_ERR(2634, "IaaSsl_Init function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    stAudioSslInit.point_number = 128;
    stAudioSslInit.sample_rate = eSampleRate;
    stAudioSslInit.mic_distance = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.u32MicDistance;
    stAudioSslInit.bf_mode = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode;
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf, &stAudioSslInit);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle == NULL)
    {
        DBG_ERR(2655, "IaaSsl_Init FAIL !!!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_SSL_ERR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config == NULL)
    {
        DBG_ERR(2662, "IaaSsl_Config function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    stAudioSslConfig.temperature = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32Temperature;
    stAudioSslConfig.noise_gate_dbfs = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32NoiseGateDbfs;
    stAudioSslConfig.direction_frame_num = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32DirectionFrameNum;
    handle = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, &stAudioSslConfig);
    if (handle == NULL)
    {
        DBG_ERR(2681, "IaaSsl_Config FAIL !!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_SSL_ERR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_BfInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BufferSize;
    AudioBfInit stAudioBfInit;
    AudioBfConfig stAudioBfConfig;
    BF_HANDLE handle;
    MI_U32 u32ChnNum;
    MI_AUDIO_SampleRate_e eSampleRate;

    MI_ASSERT("ai_api.c", 2698, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2698, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2699, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2699, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_GetBufferSize == NULL)
    {
        DBG_ERR(2711, "IaaBf_GetBufferSize function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    u32BufferSize = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_GetBufferSize();
    if (u32BufferSize == 0)
    {
        DBG_ERR(2725, "Bf buffer size is zero!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Bf buffer size is %d.\n", __FUNCTION__, 2728, u32BufferSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf = CamOsMemAlloc(u32BufferSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf == NULL)
    {
        DBG_ERR(2733, "Malloc IaaBf_GetBufferSize failed\n");
        return MI_AI_ERR_NOMEM;
    }
    memset(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf, 0, u32BufferSize);
    memset(&stAudioBfInit, 0, sizeof(AudioBfInit));
    memset(&stAudioBfConfig, 0, sizeof(AudioBfConfig));
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Init == NULL)
    {
        DBG_ERR(2744, "IaaBf_Init function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2749, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    stAudioBfInit.point_number = 128;
    stAudioBfInit.sample_rate = eSampleRate;
    stAudioBfInit.mic_distance = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfInitAttr.u32MicDistance;
    stAudioBfInit.channel = u32ChnNum;
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf, &stAudioBfInit);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle == NULL)
    {
        DBG_ERR(2765, "IaaBf_Init FAIL !!!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_BF_ERR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Config == NULL)
    {
        DBG_ERR(2772, "IaaBf_Config function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    stAudioBfConfig.noise_estimation = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32NoiseEstimation;
    stAudioBfConfig.noise_gate_dbfs = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32NoiseGateDbfs;
    stAudioBfConfig.noise_supression_mode = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32NoiseSupressionMode;
    stAudioBfConfig.output_gain = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.outputGain;
    stAudioBfConfig.temperature = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32Temperature;
    handle = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle, &stAudioBfConfig);
    if (handle == NULL)
    {
        DBG_ERR(2793, "IaaBf_Config FAIL !!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_SSL_ERR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_DoSrc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32GetSize = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8InputBuff = NULL;
    MI_U8 *pu8OutputBuff = NULL;
    MI_S32 s32BitwidthByte;
    SRC_HANDLE hSrcHandle;
    MI_U32 u32SrcUnit;
    MI_S32 s32SrcOutSample;
    MI_U32 u32ChnNum;
    FILE *fpResIn = NULL;
    FILE *fpResOut = NULL;

    MI_ASSERT("ai_api.c", 2819, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2819, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2820, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2820, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 2821, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 2822, pstOutputQueue != NULL);
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8OutputBuff;
    MI_ASSERT("ai_api.c", 2827, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 2828, pu8OutputBuff != NULL);
    MI_ASSERT("ai_api.c", 2829, _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth == E_MI_AUDIO_BIT_WIDTH_16);
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            s32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            s32BitwidthByte = 4;
            break;
        default:
            s32BitwidthByte = 0;
            DBG_ERR(2830, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
            break;
    }
    MI_ASSERT("ai_api.c", 2831, !(_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2832, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    MI_ASSERT("ai_api.c", 2835, !(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueue.s32Front != (MI_S32 *)pstInputQueue && &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueueForVqeAiIn.s32Front != (MI_S32 *)pstInputQueue && &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueueForVqeAoIn.s32Front != (MI_S32 *)pstInputQueue));
    if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueue.s32Front == (MI_S32 *)pstInputQueue && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        u32ChnNum = 1;
    }
    if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueue.s32Front == (MI_S32 *)pstInputQueue)
    {
        hSrcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle;
        fpResIn = _gastResInData[AiChn];
        fpResOut = _gastResOutData[AiChn];
    }
    else if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueueForVqeAiIn.s32Front == (MI_S32 *)pstInputQueue)
    {
        hSrcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn;
        fpResIn = _gastResInForAecAiInData[AiChn];
        fpResOut = _gastResOutForAecAiInData[AiChn];
    }
    else
    {
        hSrcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn;
        fpResIn = _gastResInForAecAoInData[AiChn];
        fpResOut = _gastResOutForAecAoInData[AiChn];
    }
    MI_ASSERT("ai_api.c", 2862, hSrcHandle != NULL);
    u32SrcUnit = 256;
    s32GetSize = (s32BitwidthByte * u32SrcUnit) * u32ChnNum;
    while (pstInputQueue->s32Size >= s32GetSize)
    {
        memset(pu8InputBuff, 0, 25600);
        memset(pu8OutputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2873, "Dev%d Chn%d Failed to call _MI_AI_QueueDraw!!!\n", AiDevId, AiChn);
            return s32Ret;
        }
        s32SrcOutSample = 0;
        if (fpResIn != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, fpResIn);
        }
        if (hSrcHandle == NULL)
        {
            DBG_ERR(2886, "Dev%d Chn%d hSrcHandle is NULL!!!!.\n", AiDevId, AiChn);
        }
        else
        {
            if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run == NULL)
            {
                DBG_ERR(2893, "Dev%d Chn%d IaaSrc_Run function pointer is NULL!!!\n", AiDevId, AiChn);
                return MI_AI_ERR_NULL_PTR;
            }
            s32SrcOutSample = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run(hSrcHandle, (short int *)pu8InputBuff, (short int *)pu8OutputBuff, u32SrcUnit);
        }
        if (((s32SrcOutSample * s32BitwidthByte) * u32ChnNum) > 25600U)
        {
            DBG_ERR(2909, "Dev%d Chn%d Src out size is too big:%d\n", AiDevId, AiChn, s32SrcOutSample * s32BitwidthByte);
            return MI_AI_ERR_NOBUF;
        }
        if (fpResOut != NULL)
        {
            fwrite(pu8OutputBuff, (s32SrcOutSample * s32BitwidthByte) * u32ChnNum, 1, fpResOut);
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, (s32SrcOutSample * s32BitwidthByte) * u32ChnNum);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2921, "Dev%d Chn%d Failed to call _MI_AI_QueueInsert!!!\n", AiDevId, AiChn);
            return s32Ret;
        }
    }
    return 0;
}

static MI_S32 _MI_AI_DoAecAlgorithm(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t *pstAiBufInfo, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32FileMaxSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.u32FileSize;
    MI_U32 u32FileSize;
    FILE *filpAecAiInWr;
    FILE *filpAecAoInWr;
    MI_S32 s32WriteSize;
    AEC_HANDLE hAecHandle;
    MI_U32 u32BitwidthByte;
    MI_U32 u32AECWrPtr;
    MI_U32 u32AECSampleUnitByte;
    MI_U32 u32AECOutBytes;
    MI_S32 s32GetSize;
    MI_U8 *pu8InputBuff = NULL;
    MI_U8 *pu8OutputBuff = NULL;
    _MI_AI_QueueInfo_t *pstAecRefQueue = NULL;
    MI_U32 u32ChnNum = 0;
    MI_AUDIO_SoundMode_e eSoundMode;
    MI_AUDIO_BitWidth_e eBitWidth;

    u32AECWrPtr = 0;
    u32AECSampleUnitByte = 0;
    u32AECOutBytes = 0;
    s32GetSize = 0;
    MI_ASSERT("ai_api.c", 2961, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2961, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 2962, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2962, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 2963, pstAiBufInfo != NULL);
    MI_ASSERT("ai_api.c", 2964, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 2965, pstOutputQueue != NULL);
    eBitWidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    MI_ASSERT("ai_api.c", 2967, eBitWidth == E_MI_AUDIO_BIT_WIDTH_16);
    switch (eBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            u32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            u32BitwidthByte = 4;
            break;
        default:
            u32BitwidthByte = 0;
            DBG_ERR(2969, "BitWidth is illegal = %u.\n", eBitWidth);
            break;
    }
    eSoundMode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    MI_ASSERT("ai_api.c", 2971, !(eSoundMode != E_MI_AUDIO_SOUND_MODE_MONO && eSoundMode != E_MI_AUDIO_SOUND_MODE_STEREO && eSoundMode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    switch (eSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2972, "eSoundmode is illegal = %u.\n", eSoundMode);
            break;
    }
    s32GetSize = pstInputQueue->s32Size;
    if (s32GetSize < (unsigned int)((u32BitwidthByte * u32ChnNum) * 128))
    {
        return 0;
    }
    if (s32GetSize > 25600)
    {
        s32GetSize = 25600;
    }
    s32GetSize -= (s32GetSize % ((u32BitwidthByte * u32ChnNum) * 128));
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8OutputBuff;
    MI_ASSERT("ai_api.c", 2990, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 2991, pu8OutputBuff != NULL);
    hAecHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle;
    MI_ASSERT("ai_api.c", 2994, hAecHandle != NULL);
    pstAecRefQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAecRefQueue;
    MI_ASSERT("ai_api.c", 2996, pstAecRefQueue != NULL);
    MI_ASSERT("ai_api.c", 2997, pstAecRefQueue->s32Size == pstInputQueue->s32Size);
    memset(pu8OutputBuff, 0, 25600);
    s32Ret = _MI_AI_QueueDraw(pstAecRefQueue, pu8OutputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3003, "AEC Ref Queue have not enough data!!!!\n");
        return 0;
    }
    memset(pu8InputBuff, 0, 25600);
    s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3011, "AEC Queue have not enough data!!!!\n");
        return 0;
    }
    if (_gastAecAiInData[AiChn] != NULL)
    {
        fwrite(pu8InputBuff, s32GetSize, 1, _gastAecAiInData[AiChn]);
    }
    if (_gastAecAoInData[AiChn] != NULL)
    {
        fwrite(pu8OutputBuff, s32GetSize, 1, _gastAecAoInData[AiChn]);
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1)
    {
        u32FileSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32FileSize;
        filpAecAiInWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].filpAecAiInWr;
        filpAecAoInWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].filpAecAoInWr;
        if (u32FileMaxSize == 0 || (u32FileMaxSize << 10) > u32FileSize)
        {
            if (filpAecAiInWr != NULL)
            {
                s32WriteSize = fwrite(pu8InputBuff, 1, s32GetSize, filpAecAiInWr);
                if (s32WriteSize < 0)
                {
                    DBG_WRN(3037, "AecAiInWr write failed\n");
                }
            }
            else DBG_WRN(3042, "Dev%dCh%d s32FdAecAiInWr is error.\n", AiDevId, AiChn);
            if (filpAecAoInWr != NULL)
            {
                s32WriteSize = fwrite(pu8OutputBuff, 1, s32GetSize, filpAecAoInWr);
                if (s32WriteSize < 0)
                {
                    DBG_WRN(3050, "FdAecAoInWr write failed\n");
                }
            }
            else DBG_WRN(3055, "Dev%dCh%d s32FdAecAoInWr is error.\n", AiDevId, AiChn);
        }
    }
    u32AECSampleUnitByte = (u32BitwidthByte * u32ChnNum) * 128;
    u32AECOutBytes = s32GetSize;
    u32AECWrPtr = 0;
    if ((u32AECOutBytes % u32AECSampleUnitByte) != 0)
    {
        DBG_WRN(3065, "u32AECOutBytes[%d] size is not aligned!!!!!\n", u32AECOutBytes);
    }
    while (u32AECOutBytes >= u32AECSampleUnitByte)
    {
        if (u32AECWrPtr >= 25600)
        {
            DBG_WRN(3072, "AEC write pointer is out of buffer.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        if (hAecHandle == NULL)
        {
            DBG_ERR(3078, "hAecHandle is NULL!!!!!!.\n");
        }
        else
        {
            if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run == NULL)
            {
                DBG_ERR(3085, "IaaAec_Run funtion pointer is NULL!!!\n");
                return MI_AI_ERR_NULL_PTR;
            }
            _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run(hAecHandle, (MI_U16 *)(&pu8InputBuff[u32AECWrPtr]), (MI_U16 *)(&pu8OutputBuff[u32AECWrPtr]));
        }
        u32AECOutBytes -= u32AECSampleUnitByte;
        u32AECWrPtr += u32AECSampleUnitByte;
    }
    if (s32GetSize != u32AECWrPtr)
    {
        DBG_WRN(3100, "u32AECWrPtr[%d] != s32GetSize[%d].\n", u32AECWrPtr, s32GetSize);
    }
    if (_gastAecOutData[AiChn] != NULL)
    {
        fwrite(pu8InputBuff, s32GetSize, 1, _gastAecOutData[AiChn]);
    }
    s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3111, "Failed to call _MI_AI_QueueInsert!!!\n");
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_New_DoAEC(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t stAiBufInfo, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 3128, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3128, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3129, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3129, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3130, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3131, pstOutputQueue != NULL);
    s32Ret = _MI_AI_DoAecAlgorithm(AiDevId, AiChn, &stAiBufInfo, pstInputQueue, pstOutputQueue);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3136, "Dev%d Chn%d failed to call _MI_AI_DoAecAlgorithm!!!\n", AiDevId, AiChn);
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_DoAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bAcousticEventDetected = 0;
    MI_BOOL bLoudSoundDetected = 0;
    MI_U8 *pu8InputBuff = NULL;
    MI_U32 u32GetSize = 0;
    MI_U32 u32BitwidthByte;
    MI_U32 u32ChnNum = 0;
    MI_AUDIO_SampleRate_e eSampleRate;
    MI_AUDIO_BitWidth_e eBitWidth;
    MI_AUDIO_SoundMode_e eSoundMode;
    MI_AED_HANDLE hAedHandle = NULL;

    MI_ASSERT("ai_api.c", 3158, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3158, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3160, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3160, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3162, pstInputQueue != NULL);
    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    MI_ASSERT("ai_api.c", 3165, !(eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    eBitWidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    MI_ASSERT("ai_api.c", 3168, eBitWidth == E_MI_AUDIO_BIT_WIDTH_16);
    switch (eBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            u32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            u32BitwidthByte = 4;
            break;
        default:
            u32BitwidthByte = 0;
            DBG_ERR(3169, "BitWidth is illegal = %u.\n", eBitWidth);
            break;
    }
    eSoundMode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    MI_ASSERT("ai_api.c", 3172, !(eSoundMode != E_MI_AUDIO_SOUND_MODE_MONO && eSoundMode != E_MI_AUDIO_SOUND_MODE_STEREO && eSoundMode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    switch (eSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(3173, "eSoundmode is illegal = %u.\n", eSoundMode);
            break;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 3175, pu8InputBuff != NULL);
    if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_8000)
    {
        u32GetSize = (u32BitwidthByte * u32ChnNum) << 8;
    }
    else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_16000)
    {
        u32GetSize = (u32BitwidthByte * u32ChnNum) << 9;
    }
    else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000)
    {
        u32GetSize = (u32BitwidthByte * u32ChnNum) << 10;
    }
    else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        u32GetSize = (u32BitwidthByte * u32ChnNum) * 1536;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run == NULL)
    {
        DBG_ERR(3197, "MI_AED_Run function pointer is NULL !!!!.\n");
        return MI_AI_ERR_NULL_PTR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult == NULL)
    {
        DBG_ERR(3203, "MI_AED_GetResult function pointer is NULL !!!!.\n");
        return MI_AI_ERR_NULL_PTR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd == NULL)
    {
        DBG_ERR(3209, "MI_AED_RunLsd function pointer is NULL !!!!.\n");
        return MI_AI_ERR_NULL_PTR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult == NULL)
    {
        DBG_ERR(3215, "MI_AED_GetLsdResult function pointer is NULL !!!!.\n");
        return MI_AI_ERR_NULL_PTR;
    }
    hAedHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAedHandle;
    if (hAedHandle == NULL)
    {
        DBG_ERR(3223, "Aed handle is NULL !!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    while (pstInputQueue->s32Size >= u32GetSize)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3233, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastAedData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize, 1, _gastAedData[AiChn]);
        }
        _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run(hAedHandle, (int16_t *)pu8InputBuff);
        bAcousticEventDetected = (MI_BOOL)_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult(hAedHandle) != 0 || bAcousticEventDetected != 0;
        _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd(hAedHandle, (int16_t *)pu8InputBuff, 0);
        bLoudSoundDetected = (MI_BOOL)_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult(hAedHandle) != 0 || bLoudSoundDetected != 0;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAcousticEventDetected = bAcousticEventDetected;
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bLoudSoundDetected = bLoudSoundDetected;
    return s32Ret;
}

static MI_S32 _MI_AI_DoVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32GetSize;
    MI_S32 s32BitwidthByte;
    MI_U32 u32ChnNum;
    MI_U8 *pu8InputBuff = NULL;
    APC_HANDLE hApcHandle = NULL;
    MI_U32 u32FileMaxSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.u32FileSize;
    MI_U32 u32FileSize = 0;
    FILE *filpVqeInWr = NULL;
    FILE *filpVqeOutWr = NULL;
    MI_S32 s32WriteSize;

    MI_ASSERT("ai_api.c", 3297, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3297, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3298, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3298, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3299, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3300, pstOutputQueue != NULL);
    MI_ASSERT("ai_api.c", 3301, _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth == E_MI_AUDIO_BIT_WIDTH_16);
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            s32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            s32BitwidthByte = 4;
            break;
        default:
            s32BitwidthByte = 0;
            DBG_ERR(3302, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
            break;
    }
    MI_ASSERT("ai_api.c", 3303, !(_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    u32ChnNum = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.u32ChnNum;
    s32GetSize = (s32BitwidthByte * u32ChnNum) * 128;
    if (pstInputQueue->s32Size < s32GetSize)
    {
        return 0;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 3313, pu8InputBuff != NULL);
    hApcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle;
    MI_ASSERT("ai_api.c", 3315, hApcHandle != NULL);
    while (pstInputQueue->s32Size >= s32GetSize)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3323, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastVqeInData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeInData[AiChn]);
        }
        if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1)
        {
            u32FileSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32FileSize;
            filpVqeInWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].filpVqeInWr;
            filpVqeOutWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].filpVqeOutWr;
            if (u32FileMaxSize == 0 || (u32FileMaxSize << 10) > u32FileSize)
            {
                if (filpVqeInWr != NULL)
                {
                    s32WriteSize = fwrite(pu8InputBuff, 1, s32GetSize, filpVqeInWr);
                    if (s32WriteSize < 0)
                    {
                        DBG_WRN(3344, "VqeInWr write failed\n");
                    }
                }
                else DBG_WRN(3349, "Dev%dCh%d s32FdVqeInWr is error.\n", AiDevId, AiChn);
            }
        }
        if (hApcHandle == NULL)
        {
            DBG_ERR(3356, "hApcHandle is NULL!!!!!.\n");
        }
        else
        {
            if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run == NULL)
            {
                DBG_ERR(3363, "IaaApc_Run function pointer is NULL!!!\n");
                return MI_AI_ERR_NULL_PTR;
            }
            s32Ret = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run(hApcHandle, (short int *)pu8InputBuff);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(3377, "IaaApc_Run failed\n");
                return MI_AI_ERR_VQE_ERR;
            }
        }
        if (_gastVqeOutData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeOutData[AiChn]);
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3390, "Failed to call _MI_AI_QueueInsert!!!\n");
            return s32Ret;
        }
        if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1)
        {
            if (u32FileMaxSize == 0 || (u32FileMaxSize << 10) > u32FileSize)
            {
                if (filpVqeOutWr != NULL)
                {
                    s32WriteSize = fwrite(pu8InputBuff, 1, s32GetSize, filpVqeOutWr);
                    if (s32WriteSize < 0)
                    {
                        DBG_WRN(3403, "VqeOutWr write failed\n");
                    }
                }
                else DBG_WRN(3408, "Dev%dCh%d s32FdVqeOutWr is error.\n", AiDevId, AiChn);
                u32FileSize = s32GetSize + u32FileSize;
            }
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32FileSize = u32FileSize;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AI_G711Encoder(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AUDIO_AencType_e eG711Type)
{
    MI_S32 s32GetSize = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIndex = 0;
    MI_U8 *pu8InputBuff = NULL;
    MI_U8 *pu8OutputBuff = NULL;

    MI_ASSERT("ai_api.c", 3433, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3433, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3434, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3434, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3435, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3436, pstOutputQueue != NULL);
    if (eG711Type != E_MI_AUDIO_AENC_TYPE_G711A && eG711Type != E_MI_AUDIO_AENC_TYPE_G711U)
    {
        DBG_ERR(3439, "Invalid G711 type!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        for (u32ChnIndex = 0; _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > u32ChnIndex; u32ChnIndex++)
        {
            if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue.s32Front == (MI_S32 *)pstInputQueue)
            {
                break;
            }
        }
        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt == u32ChnIndex)
        {
            DBG_WRN(3455, "Can't find Aenc Channel.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        u32ChnIndex = AiChn;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8InputBuff;
    pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8OutputBuff;
    MI_ASSERT("ai_api.c", 3467, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 3468, pu8OutputBuff != NULL);
    memset(pu8InputBuff, 0, 25600);
    memset(pu8OutputBuff, 0, 25600);
    if (pstInputQueue->s32Size == 0)
    {
        return 0;
    }
    if (pstInputQueue->s32Size > 0 && pstInputQueue->s32Size <= 25600)
    {
        s32GetSize = pstInputQueue->s32Size;
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3483, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastEncInData[u32ChnIndex] != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastEncInData[u32ChnIndex]);
        }
        if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder == NULL)
        {
            DBG_ERR(3495, "G711Encoder function pointer is NULL!!!\n");
            return MI_AI_ERR_NULL_PTR;
        }
        switch (eG711Type)
        {
            case E_MI_AUDIO_AENC_TYPE_G711A:
                _gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder((short int *)pu8InputBuff, pu8OutputBuff, s32GetSize >> 1, 0);
                break;
            case E_MI_AUDIO_AENC_TYPE_G711U:
                _gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder((short int *)pu8InputBuff, pu8OutputBuff, s32GetSize >> 1, 1);
                break;
            default:
                DBG_WRN(3521, "G711 Enocder Type not find:%d\n", eG711Type);
                return MI_AI_ERR_NOT_PERM;
        }
        if (_gastEncOutData[u32ChnIndex] != NULL)
        {
            fwrite(pu8OutputBuff, s32GetSize >> 1, 1, _gastEncOutData[u32ChnIndex]);
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, s32GetSize >> 1);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3533, "Failed to call _MI_AI_QueueInsert!!!\n");
            return s32Ret;
        }
        return s32Ret;
    }
    DBG_ERR(3539, "Input queue size[%d] is out of range.\n", pstInputQueue->s32Size);
    return MI_AI_ERR_AENC_ERR;
}

static MI_S32 _MI_AI_G726Encoder(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AUDIO_G726Mode_e eG726Mode)
{
    MI_S32 s32WriteSize = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32GetSize = 0;
    MI_U32 u32ChnIndex = 0;
    MI_U8 *pu8InputBuff = NULL;
    MI_U8 *pu8OutputBuff = NULL;
    stG726State_t *hG726Handle = NULL;

    MI_ASSERT("ai_api.c", 3566, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3566, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3567, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3567, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3568, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3569, pstOutputQueue != NULL);
    if (eG726Mode != E_MI_AUDIO_G726_MODE_16 && eG726Mode != E_MI_AUDIO_G726_MODE_24 && eG726Mode != E_MI_AUDIO_G726_MODE_32 && eG726Mode != E_MI_AUDIO_G726_MODE_40)
    {
        DBG_ERR(3577, "Invalid G726 Type!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        for (u32ChnIndex = 0; _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > u32ChnIndex; u32ChnIndex++)
        {
            if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue.s32Front == (MI_S32 *)pstInputQueue)
            {
                break;
            }
        }
        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt == u32ChnIndex)
        {
            DBG_WRN(3593, "Can't find Aenc Channel.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        u32ChnIndex = AiChn;
    }
    if (pstInputQueue->s32Size <= 15)
    {
        return 0;
    }
    s32GetSize = pstInputQueue->s32Size;
    s32GetSize -= (s32GetSize % 16);
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8InputBuff;
    pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8OutputBuff;
    MI_ASSERT("ai_api.c", 3613, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 3614, pu8OutputBuff != NULL);
    memset(pu8InputBuff, 0, 25600);
    memset(pu8OutputBuff, 0, 25600);
    s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3621, "Failed to call _MI_AI_QueueDraw!!!\n");
        return s32Ret;
    }
    hG726Handle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].hG726Handle;
    MI_ASSERT("ai_api.c", 3626, hG726Handle != NULL);
    if (_gastEncInData[u32ChnIndex] != NULL)
    {
        fwrite(pu8InputBuff, s32GetSize, 1, _gastEncInData[u32ChnIndex]);
    }
    if (hG726Handle == NULL)
    {
        DBG_ERR(3634, "hG726Handle is NULL!!!!!.\n");
    }
    else
    {
        if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode == NULL)
        {
            DBG_ERR(3641, "g726_encode function pointer is NULL!!!\n");
            return MI_AI_ERR_NULL_PTR;
        }
        s32WriteSize = _gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode(hG726Handle, pu8OutputBuff, (const short int *)pu8InputBuff, s32GetSize >> 1);
    }
    if (s32WriteSize <= 0)
    {
        DBG_WRN(3657, "s32WriteSize:%d\n", s32WriteSize);
        return MI_AI_ERR_AENC_ERR;
    }
    if (_gastEncOutData[u32ChnIndex] != NULL)
    {
        fwrite(pu8OutputBuff, s32WriteSize, 1, _gastEncOutData[u32ChnIndex]);
    }
    s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, s32WriteSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3669, "Failed to call _MI_AI_QueueInsert!!!\n");
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_DoAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AI_AencConfig_t *pstAiAencInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 3686, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3686, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3687, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3687, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3688, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3689, pstOutputQueue != NULL);
    MI_ASSERT("ai_api.c", 3690, pstAiAencInfo != NULL);
    switch (pstAiAencInfo->eAencType)
    {
        case E_MI_AUDIO_AENC_TYPE_G711A:
        case E_MI_AUDIO_AENC_TYPE_G711U:
            s32Ret = _MI_AI_G711Encoder(AiDevId, AiChn, pstInputQueue, pstOutputQueue, pstAiAencInfo->eAencType);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3700, "Failed to call _MI_AI_G711Encoder!!!\n");
                return s32Ret;
            }
            break;
        case E_MI_AUDIO_AENC_TYPE_G726:
            s32Ret = _MI_AI_G726Encoder(AiDevId, AiChn, pstInputQueue, pstOutputQueue, pstAiAencInfo->stAencG726Cfg.eG726Mode);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3709, "Failed to call _MI_AI_G726Encoder!!!\n");
                return s32Ret;
            }
            break;
        default:
            DBG_ERR(3715, "AencType is not find:%d\n", pstAiAencInfo->eAencType);
            s32Ret = MI_AI_ERR_NOT_PERM;
            break;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_DoSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8InputBuff = NULL;
    MI_U32 u32GetSize = 0;
    MI_U32 u32BitwidthByte = 0;
    MI_U32 u32ChnNum = 0;
    SSL_HANDLE hSslHandle = NULL;
    MI_S32 s32doa;
    MI_S32 s32Err;
    AudioSslInit stAudioSslInit;
    AudioSslConfig stAudioSslConfig;

    MI_ASSERT("ai_api.c", 3737, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3737, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3738, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3738, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3739, pstInputQueue != NULL);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(3743, "SSL only support stereo mode!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode != 0)
    {
        DBG_ERR(3749, "SSL bBfMode must be FALSE when disable Bf!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    memset(&stAudioSslInit, 0, sizeof(AudioSslInit));
    stAudioSslInit.point_number = 128;
    stAudioSslInit.sample_rate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    stAudioSslInit.mic_distance = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.u32MicDistance;
    memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
    stAudioSslConfig.direction_frame_num = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32DirectionFrameNum;
    stAudioSslConfig.noise_gate_dbfs = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32NoiseGateDbfs;
    stAudioSslConfig.temperature = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32Temperature;
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            u32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            u32BitwidthByte = 4;
            break;
        default:
            u32BitwidthByte = 0;
            DBG_ERR(3761, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
            break;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(3762, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 3765, pu8InputBuff != NULL);
    u32GetSize = (u32BitwidthByte * u32ChnNum) * 128;
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Run == NULL)
    {
        DBG_ERR(3771, "IaaSsl_Run function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Direction == NULL)
    {
        DBG_ERR(3777, "IaaSsl_Get_Direction function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Reset == NULL)
    {
        DBG_ERR(3783, "IaaSsl_Reset function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config == NULL)
    {
        DBG_ERR(3789, "IaaSsl_Config function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    hSslHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle;
    if (hSslHandle == NULL)
    {
        DBG_ERR(3797, "SSL handle is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    while (pstInputQueue->s32Size >= u32GetSize)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3807, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastSslData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize, 1, _gastSslData[AiChn]);
        }
        s32Err = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Run(hSslHandle, (short int *)pu8InputBuff);
        if (s32Err == 0)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32SslFrameIndex++;
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32SslFrameIndex != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32DirectionFrameNum)
            {
                continue;
            }
        }
        else
        {
            DBG_ERR(3830, "Dev%d Chn%d failed to call IaaSsl_Run!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_SSL_ERR;
        }
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32SslFrameIndex = 0;
        s32doa = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Direction(hSslHandle);
        if (s32doa != -32767)
        {
            if (s32doa != -112)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32SslDoa = s32doa;
            }
        }
        else
        {
            DBG_ERR(3856, "IaaSsl_Get_Direction FAIL !!!!!!!!!!\n");
            return MI_AI_ERR_SSL_ERR;
        }
        hSslHandle = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Reset(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf, &stAudioSslInit);
        if (hSslHandle == NULL)
        {
            DBG_ERR(3870, "IaaSsl_Reset FAIL !!!!!!!!!!\n");
            return MI_AI_ERR_SSL_ERR;
        }
        hSslHandle = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, &stAudioSslConfig);
        if (hSslHandle == NULL)
        {
            DBG_ERR(3884, "IaaSsl_Reset FAIL !!!!!!!!!!\n");
            return MI_AI_ERR_SSL_ERR;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AI_DoBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8InputBuff = NULL;
    MI_U32 u32GetSize = 0;
    MI_U32 u32BitwidthByte = 0;
    MI_U32 u32ChnNum = 0;
    SSL_HANDLE hSslHandle = NULL;
    BF_HANDLE hBfHandle = NULL;
    MI_S32 s32doa;
    MI_U32 u32BfDoaMode;

    MI_ASSERT("ai_api.c", 3910, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3910, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 3911, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3911, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 3912, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3913, pstOutputQueue != NULL);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(3917, "SSL and BF only support stereo mode!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSetBfDoa == 1)
    {
        u32BfDoaMode = 0;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode == 1)
    {
        u32BfDoaMode = 1;
    }
    else
    {
        u32BfDoaMode = 2;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            u32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            u32BitwidthByte = 4;
            break;
        default:
            u32BitwidthByte = 0;
            DBG_ERR(3935, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
            break;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(3936, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 3938, pu8InputBuff != NULL);
    u32GetSize = (u32BitwidthByte * u32ChnNum) * 128;
    if (u32BfDoaMode == 1)
    {
        if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Run == NULL)
        {
            DBG_ERR(3947, "IaaSsl_Run function pointer is NULL!!!\n");
            return MI_AI_ERR_NULL_PTR;
        }
        hSslHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle;
        if (hSslHandle == NULL)
        {
            DBG_ERR(3955, "SSL handle is NULL!!!\n");
            return MI_AI_ERR_NULL_PTR;
        }
    }
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Run == NULL)
    {
        DBG_ERR(3963, "IaaBf_Run function pointer is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    hBfHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle;
    if (hBfHandle == NULL)
    {
        DBG_ERR(3971, "BF handle is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    while (pstInputQueue->s32Size >= u32GetSize)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3981, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (u32BfDoaMode == 1 && _gastSslData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize, 1, _gastSslData[AiChn]);
        }
        if (_gastBfInData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize, 1, _gastBfInData[AiChn]);
        }
        if (u32BfDoaMode == 0)
        {
            s32doa = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32BfDoa;
        }
        else if (u32BfDoaMode == 1)
        {
            s32doa = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Run(hSslHandle, (short int *)pu8InputBuff);
            if (s32doa == -32767)
            {
                DBG_ERR(4013, "Dev%d Chn%d failed to IaaSsl_Run!!!\n", AiDevId, AiChn);
                return MI_AI_ERR_SSL_ERR;
            }
        }
        else
        {
            s32doa = 0;
        }
        s32Ret = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Run(hBfHandle, (short int *)pu8InputBuff, &s32doa);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(4031, "IaaBf_Run FAIL !!!!!!!!!!!!!!!\n");
            return MI_AI_ERR_BF_ERR;
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, u32GetSize >> 1);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(4038, "Failed to call _MI_AI_QueueInsert!!!\n");
            return s32Ret;
        }
        if (_gastBfOutData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize >> 1, 1, _gastBfOutData[AiChn]);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AI_SendToChnOutputPort(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8ChnBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8ChnBuff;
    MI_S32 s32GetSize = 0;

    MI_ASSERT("ai_api.c", 4063, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 4063, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 4064, AiChn >= 0);
    MI_ASSERT("ai_api.c", 4064, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 4065, pstChnQueue != NULL);
    MI_ASSERT("ai_api.c", 4066, pstFrm != NULL);
    MI_ASSERT("ai_api.c", 4068, pu8ChnBuff != NULL);
    if (pstChnQueue->s32Size >= 0 && pstChnQueue->s32Size <= 25600)
    {
        memset(pu8ChnBuff, 0, 25600);
        s32GetSize = pstChnQueue->s32Size;
        s32Ret = _MI_AI_QueueDraw(pstChnQueue, pu8ChnBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(4077, "_MI_AI_QueueDraw failed\n");
            return s32Ret;
        }
        if (_gastChnData[AiChn] != NULL)
        {
            fwrite(pu8ChnBuff, s32GetSize, 1, _gastChnData[AiChn]);
        }
        pstFrm->u32Len = s32GetSize;
        pstFrm->apVirAddr[0] = pu8ChnBuff;
        pstFrm->apVirAddr[1] = NULL;
        return s32Ret;
    }
    DBG_ERR(4092, "Chn queue size[%d] is out of range.\n", pstChnQueue->s32Size);
    return MI_AI_ERR_BUF_FULL;
}

static MI_S32 _MI_AI_SendToChnOutputPortForQueueMode(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8ChnBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8ChnBuff;
    MI_S32 s32GetSize = 0;

    MI_ASSERT("ai_api.c", 4111, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 4111, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 4112, AiChn >= 0);
    MI_ASSERT("ai_api.c", 4112, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 4113, pstChnQueue != NULL);
    MI_ASSERT("ai_api.c", 4114, pstFrm != NULL);
    if (pstChnQueue->s32Size >= 0 && pstChnQueue->s32Size <= 25600)
    {
        memset(pu8ChnBuff, 0, 25600);
        s32GetSize = pstChnQueue->s32Size;
        s32Ret = _MI_AI_QueueDraw(pstChnQueue, pu8ChnBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(4124, "_MI_AI_QueueDraw failed\n");
            return s32Ret;
        }
        if (_gastChnData[AiChn] != NULL)
        {
            fwrite(pu8ChnBuff, s32GetSize, 1, _gastChnData[AiChn]);
        }
        if (AiChn == 0)
        {
            pstFrm->u32Len = 0;
        }
        pstFrm->u32Len += s32GetSize;
        pstFrm->apVirAddr[AiChn] = pu8ChnBuff;
    }
    return s32Ret;
}

static MI_BOOL _MI_AI_OpenAecLib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle = dlopen("libAEC_LINUX.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libAEC_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GetBufferSize");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize == NULL)
    {
        DBG_WRN(4164, " %s: dlsym IaaAec_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Init");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init == NULL)
    {
        DBG_WRN(4172, " %s: dlsym IaaAec_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Config");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config == NULL)
    {
        DBG_WRN(4180, " %s: dlsym IaaAec_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Reset = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Reset");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Reset == NULL)
    {
        DBG_WRN(4188, " %s: dlsym IaaAec_Reset failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Free");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free == NULL)
    {
        DBG_WRN(4196, " %s: dlsym IaaAec_Free failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Run");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run == NULL)
    {
        DBG_WRN(4204, " %s: dlsym IaaAec_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetLibVersion = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GetLibVersion");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetLibVersion == NULL)
    {
        DBG_WRN(4212, " %s: dlsym IaaAec_GetLibVersion failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GenKey = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GenKey");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GenKey == NULL)
    {
        DBG_WRN(4220, " %s: dlsym IaaAec_GenKey failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_VerifyKey = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_VerifyKey");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_VerifyKey == NULL)
    {
        DBG_WRN(4228, " %s: dlsym IaaAec_VerifyKey failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetKeyLen = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GetKeyLen");
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetKeyLen == NULL)
    {
        DBG_WRN(4236, " %s: dlsym IaaAec_GetKeyLen failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle);
        _gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stAecLibInfo, 0, sizeof(MI_AUDIO_AecLibInfo_t));
    return 0;
}

static void _MI_AI_CloseAecLib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle);
        _gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stAecLibInfo, 0, sizeof(MI_AUDIO_AecLibInfo_t));
}

static MI_BOOL _MI_AI_OpenVqeLib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle = dlopen("libAPC_LINUX.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libAPC_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetBufferSize");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL)
    {
        DBG_WRN(4280, " %s: dlsym IaaApc_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Init");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init == NULL)
    {
        DBG_WRN(4288, " %s: dlsym IaaApc_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Config");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config == NULL)
    {
        DBG_WRN(4296, " %s: dlsym IaaApc_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Run");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run == NULL)
    {
        DBG_WRN(4304, " %s: dlsym IaaApc_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Free");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free == NULL)
    {
        DBG_WRN(4312, " %s: dlsym IaaApc_Free failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetLibVersion = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetLibVersion");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetLibVersion == NULL)
    {
        DBG_WRN(4320, " %s: dlsym IaaApc_GetLibVersion failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetVadOut = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetVadOut");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetVadOut == NULL)
    {
        DBG_WRN(4328, " %s: dlsym IaaApc_GetVadOut failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetConfig = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetConfig");
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetConfig == NULL)
    {
        DBG_WRN(4336, " %s: dlsym IaaApc_GetConfig failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle);
        _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stVqeLibInfo, 0, sizeof(MI_AUDIO_VqeLibInfo_t));
    return 0;
}

static void _MI_AI_CloseVqeLib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle);
        _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stVqeLibInfo, 0, sizeof(MI_AUDIO_VqeLibInfo_t));
}

static MI_BOOL _MI_AI_OpenSrcLib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle = dlopen("libSRC_LINUX.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libSRC_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_GetBufferSize");
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL)
    {
        DBG_WRN(4380, " %s: dlsym IaaSrc_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Init");
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init == NULL)
    {
        DBG_WRN(4388, " %s: dlsym IaaSrc_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Run");
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run == NULL)
    {
        DBG_WRN(4396, " %s: dlsym IaaSrc_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Release");
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL)
    {
        DBG_WRN(4404, " %s: dlsym IaaSrc_Release failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle);
        _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stSrcLibInfo, 0, sizeof(MI_AUDIO_SrcLibInfo_t));
    return 0;
}

static void _MI_AI_CloseSrcLib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle);
        _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stSrcLibInfo, 0, sizeof(MI_AUDIO_SrcLibInfo_t));
}

static MI_BOOL _MI_AI_OpenG711Lib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle = dlopen("libg711.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libg711.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder = dlsym(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle, "G711Encoder");
    if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder == NULL)
    {
        DBG_WRN(4447, " %s: dlsym G711Encoder failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Decoder = dlsym(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle, "G711Decoder");
    if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Decoder == NULL)
    {
        DBG_WRN(4455, " %s: dlsym G711Decoder failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Covert = dlsym(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle, "G711Covert");
    if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Covert == NULL)
    {
        DBG_WRN(4463, " %s: dlsym G711Covert failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle);
        _gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stG711LibInfo, 0, sizeof(MI_AUDIO_G711LibInfo_t));
    return 0;
}

static void _MI_AI_CloseG711Lib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle);
        _gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stG711LibInfo, 0, sizeof(MI_AUDIO_G711LibInfo_t));
}

static MI_BOOL _MI_AI_OpenG726Lib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle = dlopen("libg726.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libg726.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_init = dlsym(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle, "g726_init");
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_init == NULL)
    {
        DBG_WRN(4507, " %s: dlsym g726_init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_decode = dlsym(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle, "g726_decode");
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_decode == NULL)
    {
        DBG_WRN(4515, " %s: dlsym g726_decode failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode = dlsym(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle, "g726_encode");
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode == NULL)
    {
        DBG_WRN(4523, " %s: dlsym g726_encode failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle);
        _gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stG726LibInfo, 0, sizeof(MI_AUDIO_G726LibInfo_t));
    return 0;
}

static void _MI_AI_CloseG726Lib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle);
        _gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stG726LibInfo, 0, sizeof(MI_AUDIO_G726LibInfo_t));
}

static MI_BOOL _MI_AI_OpenAedLib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle = dlopen("libAED_LINUX.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libAED_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_Init");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init == NULL)
    {
        DBG_WRN(4566, " %s: dlsym MI_AED_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_Uninit");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit == NULL)
    {
        DBG_WRN(4574, " %s: dlsym MI_AED_Uninit failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_Run");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run == NULL)
    {
        DBG_WRN(4582, " %s: dlsym MI_AED_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_GetResult");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult == NULL)
    {
        DBG_WRN(4590, " %s: dlsym MI_AED_GetResult failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetSensitivity");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity == NULL)
    {
        DBG_WRN(4598, " %s: dlsym MI_AED_SetSensitivity failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetOperatingPoint");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint == NULL)
    {
        DBG_WRN(4606, " %s: dlsym MI_AED_SetOperatingPoint failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetVadThreshold");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold == NULL)
    {
        DBG_WRN(4614, " %s: dlsym MI_AED_SetVadThreshold failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_RunLsd");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd == NULL)
    {
        DBG_WRN(4622, " %s: dlsym MI_AED_RunLsd failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetLsdThreshold");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold == NULL)
    {
        DBG_WRN(4630, " %s: dlsym MI_AED_SetLsdThreshold failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_GetLsdResult");
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult == NULL)
    {
        DBG_WRN(4638, " %s: dlsym MI_AED_GetLsdResult failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle);
        _gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stAedLibInfo, 0, sizeof(MI_AUDIO_AedLibInfo_t));
    return 0;
}

static void _MI_AI_CloseAedLib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle);
        _gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stAedLibInfo, 0, sizeof(MI_AUDIO_AedLibInfo_t));
}

static MI_BOOL _MI_AI_OpenSslLib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle = dlopen("libSSL_LINUX.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libSSL_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_GetBufferSize");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_GetBufferSize == NULL)
    {
        DBG_WRN(4681, " %s: dlsym IaaSsl_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Init");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Init == NULL)
    {
        DBG_WRN(4689, " %s: dlsym IaaSsl_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Config");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config == NULL)
    {
        DBG_WRN(4697, " %s: dlsym IaaSsl_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Get_Config");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Config == NULL)
    {
        DBG_WRN(4705, " %s: dlsym IaaSsl_Get_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Run");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Run == NULL)
    {
        DBG_WRN(4713, " %s: dlsym IaaSsl_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Direction = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Get_Direction");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Direction == NULL)
    {
        DBG_WRN(4721, " %s: dlsym IaaSsl_Get_Direction failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Reset = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Reset");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Reset == NULL)
    {
        DBG_WRN(4729, " %s: dlsym IaaSsl_Reset failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Free = dlsym(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle, "IaaSsl_Free");
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Free == NULL)
    {
        DBG_WRN(4737, " %s: dlsym IaaSsl_Free failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle);
        _gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stSslLibInfo, 0, sizeof(MI_AUDIO_SslLibInfo_t));
    return 0;
}

static void _MI_AI_CloseSslLib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle);
        _gastAiDevInfoUsr[AiDevId].stSslLibInfo.pSslLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stSslLibInfo, 0, sizeof(MI_AUDIO_SslLibInfo_t));
}

static MI_BOOL _MI_AI_OpenBfLib(MI_AUDIO_DEV AiDevId)
{
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle = dlopen("libBF_LINUX.so", 2);
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libBF_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_GetBufferSize");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_GetBufferSize == NULL)
    {
        DBG_WRN(4780, " %s: dlsym IaaBf_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_Init");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Init == NULL)
    {
        DBG_WRN(4788, " %s: dlsym IaaBf_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_Config");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Config == NULL)
    {
        DBG_WRN(4796, " %s: dlsym IaaBf_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Get_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_Get_Config");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Get_Config == NULL)
    {
        DBG_WRN(4804, " %s: dlsym IaaBf_Get_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_Run");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Run == NULL)
    {
        DBG_WRN(4812, " %s: dlsym IaaBf_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Reset = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_Reset");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Reset == NULL)
    {
        DBG_WRN(4820, " %s: dlsym IaaBf_Reset failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Free = dlsym(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle, "IaaBf_Free");
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Free == NULL)
    {
        DBG_WRN(4828, " %s: dlsym IaaBf_Free failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle);
        _gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stBfLibInfo, 0, sizeof(MI_AUDIO_BfLibInfo_t));
    return 0;
}

static void _MI_AI_CloseBfLib(MI_AUDIO_DEV AiDevId)
{
    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle != NULL)
    {
        dlclose(_gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle);
        _gastAiDevInfoUsr[AiDevId].stBfLibInfo.pBfLibHandle = NULL;
    }
    memset(&_gastAiDevInfoUsr[AiDevId].stBfLibInfo, 0, sizeof(MI_AUDIO_BfLibInfo_t));
}

/* Two threads may come here at once. */
void _MI_AI_InitLock(void)
{
    static pthread_mutex_t stInitLock = PTHREAD_MUTEX_INITIALIZER;
    MI_U32 u32DevIdx;
    MI_U32 u32ChnIdx;
    MI_U32 u32DevNum = _MI_AI_GetDevNumOfChip();

    pthread_mutex_lock(&stInitLock);
    if (bInitLock == 0)
    {
        for (u32DevIdx = 0; u32DevIdx < u32DevNum; u32DevIdx++)
        {
            _MI_AIO_RwLockInit(&_gastAiDevInfoUsr[u32DevIdx].stDevRwSem);
            for (u32ChnIdx = 0; u32ChnIdx < 8; u32ChnIdx++)
            {
                _MI_AIO_RwLockInit(&_gastAiDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnBaseRwSem);
                _MI_AIO_RwLockInit(&_gastAiDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnControlRwSem);
                _MI_AIO_RwLockInit(&_gastAiDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnAlgorithmRwSem);
            }
        }
        bInitLock = 1;
    }
    pthread_mutex_unlock(&stInitLock);
}

MI_S32 MI_AI_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetPubAttr_t stSetPubAttr;

    _MI_AI_InitLock();
    MI_ASSERT("ai_api.c", 6442, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6442, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 6445, pstAttr != NULL);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    if (pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_ERR(6457, "Invalid sample rate!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->eBitwidth != E_MI_AUDIO_BIT_WIDTH_16)
    {
        DBG_ERR(6465, "Invalid bit width!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO && pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO && pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        DBG_ERR(6475, "Invalid sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->u32PtNumPerFrm == 0 || pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate)
    {
        DBG_ERR(6483, "Invalid PtNum!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if ((AiDevId == 2 || AiDevId == 4 || AiDevId == 4 || AiDevId == 5) && pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_MASTER && pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_SLAVE && pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_MASTER && pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_SLAVE)
    {
        DBG_ERR(6500, "Invalid I2S Mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else
    {
        if (_gastAiDevInfoUsr[AiDevId].bDevEnable == 1)
        {
            DBG_ERR(6509, "Dev%d is already enable!!!\n", AiDevId);
            s32Ret = MI_AI_ERR_NOT_PERM;
        }
        else
        {
            memset(&stSetPubAttr, 0, sizeof(MI_AI_SetPubAttr_t));
            stSetPubAttr.AiDevId = AiDevId;
            memcpy(&stSetPubAttr.stAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
            s32Ret = MI_SYSCALL(MI_AI_SET_PUB_ATTR, &stSetPubAttr);
            if (s32Ret == MI_SUCCESS)
            {
                _gastAiDevInfoUsr[AiDevId].bDevAttrSet = 1;
                memcpy(&_gastAiDevInfoUsr[AiDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
            }
            else DBG_ERR(6525, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetPubAttr_t stGetPubAttr;

    _MI_AI_InitLock();
    MI_ASSERT("ai_api.c", 6542, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6542, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 6545, pstAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    memset(&stGetPubAttr, 0, sizeof(MI_AI_GetPubAttr_t));
    stGetPubAttr.AiDevId = AiDevId;
    s32Ret = MI_SYSCALL(MI_AI_GET_PUB_ATTR, &stGetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetPubAttr.stAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else DBG_ERR(6559, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bHasDevEnable;
    MI_U32 u32ChnIdx;

    MI_ASSERT("ai_api.c", 6575, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6575, _MI_AI_GetDevNumOfChip() > AiDevId);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    bHasDevEnable = MI_AI_USER_CHECK_DEV_ENABLE();
    if (bHasDevEnable != 0)
    {
        s32Ret = MI_AI_ERR_BUSY;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevAttrSet != 1)
    {
        DBG_ERR(6589, "Dev%d has not be set pub attribute.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        s32Ret = MI_SYSCALL(MI_AI_ENABLE, &AiDevId);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_AI_OpenAecLib(AiDevId);
            _MI_AI_OpenVqeLib(AiDevId);
            _MI_AI_OpenSrcLib(AiDevId);
            _MI_AI_OpenG711Lib(AiDevId);
            _MI_AI_OpenG726Lib(AiDevId);
            _MI_AI_OpenAedLib(AiDevId);
            _MI_AI_OpenSslLib(AiDevId);
            _MI_AI_OpenBfLib(AiDevId);
            _gastAiDevInfoUsr[AiDevId].bDevEnable = 1;
            for (u32ChnIdx = 0; _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > u32ChnIdx; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
            }
        }
        else DBG_ERR(6630, "Dev%d failed to enable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_ASSERT("ai_api.c", 6657, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6657, _MI_AI_GetDevNumOfChip() > AiDevId);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        for (u32ChnIdx = 0; u32ChnIdx <= 7; u32ChnIdx++)
        {
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bChanEnable == 1)
            {
                DBG_ERR(6673, "Dev%d Chn%d is enable.\n", AiDevId, u32ChnIdx);
                s32Ret = MI_AI_ERR_BUSY;
                goto out;
            }
        }
        s32Ret = MI_SYSCALL(MI_AI_DISABLE, &AiDevId);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_AI_CloseAecLib(AiDevId);
            _MI_AI_CloseVqeLib(AiDevId);
            _MI_AI_CloseSrcLib(AiDevId);
            _MI_AI_CloseG711Lib(AiDevId);
            _MI_AI_CloseG726Lib(AiDevId);
            _MI_AI_CloseAedLib(AiDevId);
            _MI_AI_CloseSslLib(AiDevId);
            _MI_AI_CloseBfLib(AiDevId);
            for (u32ChnIdx = 0; _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > u32ChnIdx; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bMute = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
            }
            _gastAiDevInfoUsr[AiDevId].bDevEnable = 0;
        }
        else DBG_ERR(6707, "Dev%d failed to disable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Err = 0;
    MI_AI_EnableChn_t stEnableChn;
    MI_AI_DisableChn_t stDisableChn;
    MI_BOOL bInitSuccess = 1;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd;

    MI_ASSERT("ai_api.c", 6735, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6735, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 6738, AiChn >= 0);
    MI_ASSERT("ai_api.c", 6738, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u16ChanlNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u16ChanlNum = 2;
            break;
        default:
            u16ChanlNum = 0;
            DBG_ERR(6746, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
            break;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            u32BitWidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            u32BitWidthByte = 4;
            break;
        default:
            u32BitWidthByte = 0;
            DBG_ERR(6747, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
            break;
    }
    u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE && AiChn != 0)
    {
        DBG_ERR(6755, "Queue mode only support channel 0!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(6762, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stEnableChn, 0, sizeof(MI_AI_EnableChn_t));
        stEnableChn.AiDevId = AiDevId;
        stEnableChn.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_CHN, &stEnableChn);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff = CamOsMemAlloc(25600);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff = CamOsMemAlloc(25600);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff = CamOsMemAlloc(25600);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff == NULL || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff == NULL || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff == NULL)
                {
                    bInitSuccess = 0;
                    s32Ret = MI_AI_ERR_NOMEM;
                    break;
                }
                s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                    s32Ret = MI_AI_ERR_NOMEM;
                    break;
                }
                s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stGarbageQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                    s32Ret = MI_AI_ERR_NOMEM;
                    break;
                }
            }
            if (bInitSuccess == 0)
            {
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnQueue);
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stGarbageQueue);
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff != NULL)
                    {
                        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff = NULL;
                    }
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff != NULL)
                    {
                        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff = NULL;
                    }
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff != NULL)
                    {
                        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff = NULL;
                    }
                }
                DBG_ERR(6852, "Enable channel fail!!!\n");
                goto out3;
            }
            _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_SRC, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd == -1)
            {
                stChnPort.eModId = E_MI_MODULE_ID_AI;
                stChnPort.u32DevId = AiDevId;
                stChnPort.u32ChnId = AiChn;
                stChnPort.u32PortId = 0;
                s32Ret = MI_SYS_GetFd(&stChnPort, &s32Fd);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(6872, "Dev%d Chn%d failed to MI_SYS_GetFd!!!\n", AiDevId, AiChn);
                }
                MI_ASSERT("ai_api.c", 6874, s32Fd != -1);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = s32Fd;
            }
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = 1;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnId = AiChn;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = 1;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = 0;
        }
        else DBG_ERR(6887, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
out3:
    if (bInitSuccess == 0)
    {
        memset(&stDisableChn, 0, sizeof(MI_AI_DisableChn_t));
        stDisableChn.AiDevId = AiDevId;
        stDisableChn.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_CHN, &stDisableChn);
        if (s32Err != 0)
        {
            DBG_ERR(6899, "Dev%d Chn%d failed to disable channel in impl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DupChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_gastAiDevInfoUsr[AiDevId].bDevAttrSet == 0)
    {
        s32Ret = MI_AI_GetPubAttr(AiDevId, &_gastAiDevInfoUsr[AiDevId].stDevAttr);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = 1;
    }
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable == 0)
    {
        s32Ret = MI_AI_Enable(AiDevId);
        if (s32Ret != MI_SUCCESS)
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
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 6942, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6942, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 6945, AiChn >= 0);
    MI_ASSERT("ai_api.c", 6945, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(6953, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableChn, 0, sizeof(MI_AI_DisableChn_t));
        stDisableChn.AiDevId = AiDevId;
        stDisableChn.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_CHN, &stDisableChn);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1)
            {
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr != NULL)
                    {
                        fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr = NULL;
                    }
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr != NULL)
                    {
                        fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr = NULL;
                    }
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr != NULL)
                    {
                        fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr = NULL;
                    }
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr != NULL)
                    {
                        fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr = NULL;
                    }
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = 0;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8InputBuff = NULL;
                CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8OutputBuff = NULL;
                CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pu8ChnBuff = NULL;
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnQueue);
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stGarbageQueue);
            }
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_SRC);
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_CHN);
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd != -1)
            {
                MI_SYS_CloseFd(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = -1;
            }
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = 0;
        }
        else DBG_ERR(7048, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

/* Waits for a frame with the two locks of the caller put down, so that the device can be
   stopped meanwhile. They are held again on return: look at the channel once more then. */
static MI_S32 _MI_AI_WaitFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32MilliSec)
{
    _MI_AI_DevInfoUsr_t *pstDev = &_gastAiDevInfoUsr[AiDevId];
    struct timespec stStart, stNow;
    struct pollfd stPoll;
    MI_S32 s32Ret, s32Wait;

    clock_gettime(CLOCK_MONOTONIC, &stStart);
    for (;;)
    {
        if (pstDev->bDevEnable != 1 || pstDev->astChanInfo[AiChn].bChanEnable != 1)
            return 0;
        stPoll.fd = pstDev->astChanInfo[AiChn].s32ChnFd;
        stPoll.events = POLLIN;
        s32Ret = poll(&stPoll, 1, 0);
        if (s32Ret != 0)
            return s32Ret;
        s32Wait = 100;
        if (s32MilliSec != -1)
        {
            long long s64Left;

            clock_gettime(CLOCK_MONOTONIC, &stNow);
            s64Left = s32MilliSec - ((stNow.tv_sec - stStart.tv_sec) * 1000LL + (stNow.tv_nsec - stStart.tv_nsec) / 1000000);
            if (s64Left <= 0)
                return 0;
            if (s64Left < s32Wait)
                s32Wait = s64Left;
        }
        _MI_AIO_ReadUnlock(&pstDev->astChanInfo[AiChn].stChnBaseRwSem);
        _MI_AIO_ReadUnlock(&pstDev->stDevRwSem);
        s32Ret = poll(&stPoll, 1, s32Wait);
        _MI_AIO_ReadLock(&pstDev->stDevRwSem);
        _MI_AIO_ReadLock(&pstDev->astChanInfo[AiChn].stChnBaseRwSem);
        if (s32Ret < 0)
            return s32Ret;
    }
}

MI_S32 MI_AI_GetFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIndex = 0;
    MI_U8 *pu8ChnData = NULL;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;
    MI_U32 u32BufIndex = 0;
    MI_U32 u32CopySize = 0;
    MI_U32 u32SrcChnCnt = 0;
    MI_U32 u32ChnCnt = 0;
    MI_SYS_BufInfo_t stAiBufInfo;
    MI_SYS_BUF_HANDLE hAiHandle = 0;
    MI_SYS_ChnPort_t stAiChnOutputPort0;
    MI_BOOL bGetChnAlgLock = 0;
    MI_AI_AencConfig_t *pstAiAencInfo = NULL;
    MI_BOOL bVqeEnable = 0;
    MI_BOOL bApcEnable = 0;
    MI_BOOL bAecEnable = 0;
    MI_BOOL bResampleEnbale = 0;
    MI_BOOL bAencEnable = 0;
    MI_BOOL bAedEnable = 0;
    MI_BOOL bSslEnable = 0;
    MI_BOOL bBfEnable = 0;
    MI_BOOL bResampleForVqe = 0;
    MI_BOOL bSetBfDoa = 0;
    _MI_AI_QueueInfo_t *pstSrcQueue = NULL;
    _MI_AI_QueueInfo_t *pstAecQueue = NULL;
    _MI_AI_QueueInfo_t *pstAecRefQueue = NULL;
    _MI_AI_QueueInfo_t *pstApcQuque = NULL;
    _MI_AI_QueueInfo_t *pstAencQueue = NULL;
    _MI_AI_QueueInfo_t *pstAedQueue = NULL;
    _MI_AI_QueueInfo_t *pstSslQueue = NULL;
    _MI_AI_QueueInfo_t *pstChnQueue = NULL;
    _MI_AI_QueueInfo_t *pstSrcQueueForVqeAiIn = NULL;
    _MI_AI_QueueInfo_t *pstSrcQueueForVqeAoIn = NULL;
    _MI_AI_QueueInfo_t *pstGarbageQueue = NULL;
    _MI_AI_QueueInfo_t *pstBfQueue = NULL;

    MI_ASSERT("ai_api.c", 7124, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 7124, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 7127, AiChn >= 0);
    MI_ASSERT("ai_api.c", 7127, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 7130, pstFrm != NULL);
    if (s32MilliSec < 0 && s32MilliSec != -1)
    {
        DBG_ERR(7135, "Invalid paramter s32MilliSec!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd == -1)
    {
        DBG_ERR(7160, "Dev%d Chn%d Fd:%d is error!!!\n", AiDevId, AiChn, _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
        s32Ret = MI_AI_ERR_SYS_NOTREADY;
    }
    else
    {
        memset(pstFrm, 0, sizeof(MI_AUDIO_Frame_t));
        stAiChnOutputPort0.eModId = E_MI_MODULE_ID_AI;
        stAiChnOutputPort0.u32DevId = AiDevId;
        stAiChnOutputPort0.u32ChnId = AiChn;
        stAiChnOutputPort0.u32PortId = 0;
        memset(&stAiBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
        s32Ret = _MI_AI_WaitFrame(AiDevId, AiChn, s32MilliSec);
        if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
        {
            s32Ret = MI_AI_ERR_NOT_ENABLED;
        }
        else if (s32Ret <= 0)
        {
            s32Ret = MI_AI_ERR_NOBUF;
        }
        else
        {
            s32Ret = MI_SYS_ChnOutputPortGetBuf(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle);
            if (s32Ret != MI_SUCCESS) goto out3;
            _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
            bGetChnAlgLock = 1;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = hAiHandle;
            u32BufIndex = stAiBufInfo.stRawData.u64SeqNum;
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq != u32BufIndex)
            {
                DBG_WRN(7284, "Dev%d Chn%d Buffer(s) is lost due to slow fetching!!!\n", AiDevId, AiChn);
                DBG_WRN(7286, "Current buf index[%d], recording buf index[%d].\n", u32BufIndex, _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = u32BufIndex;
            }
            pstFrm->eBitwidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
            pstFrm->eSoundmode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
            pstFrm->u64TimeStamp = stAiBufInfo.u64Pts;
            pstFrm->u32Seq = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
            pstFrm->u32Len = stAiBufInfo.stRawData.u32BufSize;
            pstFrm->u32SrcPcmLen = stAiBufInfo.stRawData.u32BufSize;
            pstFrm->apVirAddr[0] = stAiBufInfo.stRawData.pVirAddr;
            pstFrm->apSrcPcmVirAddr[0] = stAiBufInfo.stRawData.pVirAddr;
            for (u32ChnIndex = 1; u32ChnIndex <= 7; u32ChnIndex++)
            {
                pstFrm->apVirAddr[u32ChnIndex] = NULL;
                pstFrm->apSrcPcmVirAddr[u32ChnIndex] = NULL;
            }
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                if (AiDevId != 2)
                {
                    u32CopySize = pstFrm->u32Len >> 1;
                    u32SrcChnCnt = 1;
                }
                else
                {
                    u32CopySize = pstFrm->u32Len;
                    u32SrcChnCnt = 0;
                }
                u32ChnCnt = 1;
                _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute == 1)
                {
                    memset(pstFrm->apVirAddr[0], 0, u32CopySize);
                }
                _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                if (AiDevId != 2)
                {
                    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt == 1)
                    {
                        u32SrcChnCnt = 1;
                    }
                    else
                    {
                        u32SrcChnCnt = 2;
                    }
                    u32CopySize = pstFrm->u32Len / (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt + u32SrcChnCnt);
                }
                else
                {
                    u32CopySize = pstFrm->u32Len / _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
                    u32SrcChnCnt = 0;
                }
                u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
                for (u32ChnIndex = 1; _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > u32ChnIndex; u32ChnIndex++)
                {
                    pstFrm->apVirAddr[u32ChnIndex] = pstFrm->apVirAddr[0] + (u32CopySize * u32ChnIndex);
                    pstFrm->apSrcPcmVirAddr[u32ChnIndex] = pstFrm->apVirAddr[u32ChnIndex];
                    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute == 1)
                    {
                        memset(pstFrm->apVirAddr[u32ChnIndex], 0, u32CopySize);
                    }
                    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
                }
            }
            if (pstAecFrm != NULL)
            {
                pstAecFrm->stRefFrame.eBitwidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
                pstAecFrm->stRefFrame.eSoundmode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
                pstAecFrm->stRefFrame.u64TimeStamp = stAiBufInfo.u64Pts;
                pstAecFrm->stRefFrame.u32Seq = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
                for (u32ChnIndex = 0; u32ChnIndex <= 7; u32ChnIndex++)
                {
                    pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = NULL;
                }
                if (AiDevId != 2)
                {
                    pstAecFrm->stRefFrame.u32Len = u32CopySize * u32SrcChnCnt;
                    pstAecFrm->bValid = 1;
                    for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
                    {
                        pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = stAiBufInfo.stRawData.pVirAddr + ((stAiBufInfo.stRawData.u32BufSize / (u32ChnCnt + u32SrcChnCnt)) * (u32ChnCnt + u32ChnIndex));
                    }
                }
                else
                {
                    pstAecFrm->stRefFrame.u32Len = 0;
                    pstAecFrm->bValid = 0;
                }
            }
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq++;
            pstAiAencInfo = &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAencConfig;
            bResampleEnbale = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable;
            bVqeEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable;
            bApcEnable = (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAgcOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAnrOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bEqOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bHpfOpen != 0) && bVqeEnable != 0;
            bAecEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen != 0 && bVqeEnable != 0;
            bAencEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable;
            bAedEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable;
            bSslEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable;
            bBfEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable;
            bResampleForVqe = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe;
            bSetBfDoa = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSetBfDoa;
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
                pu8ChnData = stAiBufInfo.stRawData.pVirAddr;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIndex = u32ChnStart; u32ChnIndex < u32ChnEnd; u32ChnIndex++)
            {
                if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
                {
                    pu8ChnData = pstFrm->apVirAddr[u32ChnIndex];
                }
                pstSrcQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stSrcQueue;
                pstAecQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAecQueue;
                if (AiDevId != 2 && bAecEnable != 0)
                {
                    pstAecRefQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAecRefQueue;
                }
                pstApcQuque = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stApcQuque;
                pstAencQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue;
                pstChnQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stChnQueue;
                pstAedQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAedQueue;
                pstSslQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stSslQueue;
                pstSrcQueueForVqeAiIn = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stSrcQueueForVqeAiIn;
                pstSrcQueueForVqeAoIn = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stSrcQueueForVqeAoIn;
                pstGarbageQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stGarbageQueue;
                pstBfQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stBfQueue;
                if (bAedEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstAedQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7464, "_MI_AI_QueueInsert failed\n");
                        DBG_WRN(7466, "Aed Queue has not enough size!!!current size[%d] max size[%d].\n", pstAedQueue->s32Size, pstAedQueue->s32Max);
                    }
                }
                if (bSslEnable != 0 && (bBfEnable == 0 || (bBfEnable == 1 && bSetBfDoa == 1)))
                {
                    s32Ret = _MI_AI_QueueInsert(pstSslQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7477, "_MI_AI_QueueInsert failed\n");
                        DBG_WRN(7479, "Aed Queue has not enough size!!!current size[%d] max size[%d].\n", pstSslQueue->s32Size, pstSslQueue->s32Max);
                    }
                }
                if (bResampleForVqe != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstSrcQueueForVqeAiIn, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7488, "_MI_AI_QueueInsert failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
                        {
                            s32Ret = _MI_AI_QueueInsert(pstSrcQueueForVqeAoIn, &pu8ChnData[u32CopySize], u32CopySize);
                        }
                        else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
                        {
                            s32Ret = _MI_AI_QueueInsert(pstSrcQueueForVqeAoIn, stAiBufInfo.stRawData.pVirAddr + ((_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt + (u32ChnIndex % u32SrcChnCnt)) * u32CopySize), u32CopySize);
                        }
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7513, "_MI_AI_QueueInsert failed\n");
                            goto out4;
                        }
                    }
                }
                else if (bAecEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstAecQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7524, "_MI_AI_QueueInsert failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
                        {
                            s32Ret = _MI_AI_QueueInsert(pstAecRefQueue, &pu8ChnData[u32CopySize], u32CopySize);
                        }
                        else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
                        {
                            s32Ret = _MI_AI_QueueInsert(pstAecRefQueue, stAiBufInfo.stRawData.pVirAddr + ((_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt + (u32ChnIndex % u32SrcChnCnt)) * u32CopySize), u32CopySize);
                        }
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7550, "_MI_AI_QueueInsert failed\n");
                            goto out4;
                        }
                    }
                }
                else if (bBfEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstBfQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7561, "_MI_AI_QueueInsert failed\n");
                        goto out4;
                    }
                }
                else if (bApcEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstApcQuque, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7571, "_MI_AI_QueueInsert failed\n");
                        goto out4;
                    }
                }
                else if (bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstSrcQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7581, "_MI_AI_QueueInsert failed\n");
                        goto out4;
                    }
                }
                else if (bAencEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstAencQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7591, "_MI_AI_QueueInsert failed\n");
                        goto out4;
                    }
                }
                if (_gastPcmData[u32ChnIndex] != NULL)
                {
                    fwrite(pu8ChnData, u32CopySize, 1, _gastPcmData[u32ChnIndex]);
                }
                if (bAedEnable != 0)
                {
                    s32Ret = _MI_AI_DoAed(AiDevId, u32ChnIndex, pstAedQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7608, "_MI_AI_DoAed failed\n");
                    }
                }
                if (bSslEnable != 0 && (bBfEnable == 0 || (bBfEnable == 1 && bSetBfDoa == 1)))
                {
                    s32Ret = _MI_AI_DoSsl(AiDevId, u32ChnIndex, pstSslQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7619, "_MI_AI_DoSsl failed\n");
                        goto out4;
                    }
                }
                if (bResampleForVqe != 0 && bAecEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstAecQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7631, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstAecRefQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7641, "_MI_AI_DoSrc failed\n");
                            goto out4;
                        }
                    }
                }
                else if (bResampleForVqe != 0 && bBfEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstBfQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7652, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7662, "_MI_AI_DoSrc failed\n");
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                }
                else if (bResampleForVqe != 0 && bApcEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstApcQuque);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7674, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7684, "_MI_AI_DoSrc failed\n");
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                }
                else if (bResampleForVqe != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7696, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7706, "_MI_AI_DoSrc failed\n");
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                }
                else if (bResampleForVqe != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7718, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7728, "_MI_AI_DoSrc failed\n");
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                }
                else if (bResampleForVqe != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7740, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(7750, "_MI_AI_DoSrc failed\n");
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                    }
                }
out2:
                if (bAecEnable != 0 && bBfEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstBfQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7764, "_MI_AI_DoAEC failed\n");
                        goto out4;
                    }
                }
                else if (bAecEnable != 0 && bApcEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstApcQuque);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7774, "_MI_AI_DoAEC failed\n");
                        goto out4;
                    }
                }
                else if (bAecEnable != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7784, "_MI_AI_DoAEC failed\n");
                        goto out4;
                    }
                }
                else if (bAecEnable != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7794, "_MI_AI_DoAEC failed\n");
                        goto out4;
                    }
                }
                else if (bAecEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7804, "_MI_AI_DoAEC failed\n");
                        goto out4;
                    }
                }
                if (bBfEnable != 0 && bApcEnable != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstApcQuque);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7816, "_MI_AI_DoSslAndBf failed\n");
                        goto out4;
                    }
                }
                else if (bBfEnable != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7826, "_MI_AI_DoSslAndBf failed\n");
                        goto out4;
                    }
                }
                else if (bBfEnable != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7836, "_MI_AI_DoSslAndBf failed\n");
                        goto out4;
                    }
                }
                else if (bBfEnable != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7846, "_MI_AI_DoSslAndBf failed\n");
                        goto out4;
                    }
                }
                if (bApcEnable != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoVqe(AiDevId, u32ChnIndex, pstApcQuque, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7858, "_MI_AI_DoVqe failed\n");
                        goto out4;
                    }
                }
                else if (bApcEnable != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoVqe(AiDevId, u32ChnIndex, pstApcQuque, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7868, "_MI_AI_DoVqe failed\n");
                        goto out4;
                    }
                }
                else if (bApcEnable != 0)
                {
                    s32Ret = _MI_AI_DoVqe(AiDevId, u32ChnIndex, pstApcQuque, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7878, "_MI_AI_DoVqe failed\n");
                        goto out4;
                    }
                }
                if (bResampleEnbale != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueue, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7890, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                }
                else if (bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueue, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7900, "_MI_AI_DoSrc failed\n");
                        goto out4;
                    }
                }
                if (bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoAenc(AiDevId, u32ChnIndex, pstAencQueue, pstChnQueue, pstAiAencInfo);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7912, "_MI_AI_DoAenc failed\n");
                        goto out4;
                    }
                }
                if (bResampleForVqe != 0 || bAecEnable != 0 || bBfEnable != 0 || bApcEnable != 0 || bResampleEnbale != 0 || bAencEnable != 0)
                {
                    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
                    {
                        s32Ret = _MI_AI_SendToChnOutputPort(AiDevId, u32ChnIndex, pstChnQueue, pstFrm, pstAecFrm);
                    }
                    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
                    {
                        s32Ret = _MI_AI_SendToChnOutputPortForQueueMode(AiDevId, u32ChnIndex, pstChnQueue, pstFrm, pstAecFrm);
                    }
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(7937, "_MI_AI_SendToChnOutputPort failed\n");
                        goto out4;
                    }
                }
                else if (_gastChnData[u32ChnIndex] != NULL)
                {
                    fwrite(pu8ChnData, u32CopySize, 1, _gastChnData[u32ChnIndex]);
                }
            }
            if (bResampleForVqe == 0 && bAecEnable == 0 && bBfEnable == 0 && bApcEnable == 0 && bResampleEnbale == 0 && bAencEnable == 0 && AiDevId != 2)
            {
                pstFrm->u32Len -= (u32CopySize * u32SrcChnCnt);
            }
            if (AiDevId != 2)
            {
                pstFrm->u32SrcPcmLen -= (u32CopySize * u32SrcChnCnt);
            }
        }
    }
    goto out3;

out4:
    MI_SYS_ChnOutputPortPutBuf(hAiHandle);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
out3:
    if (bGetChnAlgLock != 0)
    {
        _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_ReleaseFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32i;

    MI_ASSERT("ai_api.c", 8001, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8001, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 8002, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8002, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 8003, pstFrm != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle == 0)
    {
        DBG_ERR(8030, "Dev%d Chn%d has no frame to release.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else
    {
        MI_SYS_ChnOutputPortPutBuf(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
        for (u32i = 0; u32i <= 7; u32i++)
        {
            pstFrm->apVirAddr[u32i] = NULL;
        }
        pstFrm->u32Len = 0;
        if (pstAecFrm != NULL && pstAecFrm->bValid == 1)
        {
            for (u32i = 0; u32i <= 7; u32i++)
            {
                pstAecFrm->stRefFrame.apVirAddr[u32i] = NULL;
            }
            pstAecFrm->stRefFrame.u32Len = 0;
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetChnParam_t stSetChnParam;
    MI_BOOL bEnableGainSetting = 0;

    MI_ASSERT("ai_api.c", 8064, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8064, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 8065, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8065, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 8066, pstChnParam != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8090, "Device is not enable!!!\n");
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
        if (bEnableGainSetting == 1)
        {
            if (pstChnParam->stChnGain.s16RearGain < -60 || pstChnParam->stChnGain.s16RearGain > 30)
            {
                DBG_ERR(8101, "Rear Gain only support -60 ~ 30 dB!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
            else if (AiDevId == 0 || AiDevId == 4)
            {
                if (pstChnParam->stChnGain.s16FrontGain < 0 || pstChnParam->stChnGain.s16FrontGain > 21)
                {
                    DBG_ERR(8112, "Amic Front Gain only support 0~21!!!\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
                else
                {
                    goto out;
                }
            }
            else if (AiDevId == 3)
            {
                if (pstChnParam->stChnGain.s16FrontGain >= 0 && pstChnParam->stChnGain.s16FrontGain <= 7) goto out;
                DBG_ERR(8122, "Linein Front Gain only support 0~7!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
            else
            {
                if (AiDevId != 2 && AiDevId != 4) goto out;
                DBG_ERR(8129, "Device I2S Rx does not support gain setting!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
        }
        else
        {
out:
            if (bEnableGainSetting == 0)
            {
                DBG_ERR(8137, "No parameters need to be set!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
            else
            {
                memset(&stSetChnParam, 0, sizeof(MI_AI_SetChnParam_t));
                stSetChnParam.AiDevId = AiDevId;
                stSetChnParam.AiChn = AiChn;
                memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AI_ChnParam_t));
                s32Ret = MI_SYSCALL(MI_AI_SET_CHN_PARAM, &stSetChnParam);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(8149, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
                }
            }
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnParam_t stGetChnParam;

    MI_ASSERT("ai_api.c", 8164, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8164, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 8165, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8165, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 8166, pstChnParam != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8173, "Device is not enable!!!\n");
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stGetChnParam, 0, sizeof(MI_AI_GetChnParam_t));
        stGetChnParam.AiDevId = AiDevId;
        stGetChnParam.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_GET_CHN_PARAM, &stGetChnParam);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AI_ChnParam_t));
        }
        else DBG_ERR(8188, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_SampleRate_e eInSampleRate;
    MI_AI_EnableReSmp_t stEnableResmp;
    MI_AI_DisableReSmp_t stDisableResmp;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT("ai_api.c", 8216, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8216, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 8217, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8217, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 8218, !(eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eInSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    else
    {
        eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    }
    if (eOutSampleRate == eInSampleRate)
    {
        DBG_ERR(8237, "Don't need to resample!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8244, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8251, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable == 1)
    {
        DBG_ERR(8258, "Dev%d Chn%d has been enable resample!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else
    {
        memset(&stEnableResmp, 0, sizeof(MI_AI_EnableReSmp_t));
        stEnableResmp.AiDevId = AiDevId;
        stEnableResmp.AiChn = AiChn;
        stEnableResmp.eOutSampleRate = eOutSampleRate;
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_MONO:
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(8269, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                break;
        }
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                u32BitWidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                u32BitWidthByte = 4;
                break;
            default:
                u32BitWidthByte = 0;
                DBG_ERR(8270, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
                break;
        }
        u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_RE_SMP, &stEnableResmp);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                    break;
                }
                s32Ret = _MI_AI_ReSmpInit(AiDevId, u32ChnIdx, eOutSampleRate);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(8302, "Dev%d Chn%d failed to call _MI_AI_ReSmpInit!!!\n", AiDevId, u32ChnIdx);
                    bInitSuccess = 0;
                    break;
                }
            }
            if (bInitSuccess == 0)
            {
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueue);
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle != NULL)
                    {
                        if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL)
                        {
                            DBG_ERR(8318, "IaaSrc_Release function pointer is NULL!!!\n");
                            s32Ret = MI_AI_ERR_NULL_PTR;
                            break;
                        }
                        _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle = NULL;
                    }
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf != NULL)
                    {
                        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf = NULL;
                    }
                }
            }
            else
            {
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES, eInSampleRate, eOutSampleRate);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable = 1;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].eOutResampleRate = eOutSampleRate;
            }
        }
        else DBG_ERR(8348, "Dev%d Chn%d failed to enable resample!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    if (bInitSuccess == 0)
    {
        memset(&stDisableResmp, 0, sizeof(MI_AI_DisableReSmp_t));
        stDisableResmp.AiDevId = AiDevId;
        stDisableResmp.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_RE_SMP, &stDisableResmp);
        if (s32Err != 0)
        {
            DBG_ERR(8364, "Dev%d Chn%d failed to disable resample!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableReSmp_t stDisableResmp;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 8387, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8387, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 8388, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8388, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8396, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8403, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableResmp, 0, sizeof(MI_AI_DisableReSmp_t));
        stDisableResmp.AiDevId = AiDevId;
        stDisableResmp.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_RE_SMP, &stDisableResmp);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueue);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle != NULL)
                {
                    if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL)
                    {
                        DBG_ERR(8443, "IaaSrc_Release function pointer is NULL!!!\n");
                        s32Ret = MI_AI_ERR_NULL_PTR;
                        goto out;
                    }
                    _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf = NULL;
                }
            }
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES);
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable = 0;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnNum = 0;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_AI_SetVqeAttr_t stSetVqeAttr;
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;
    MI_BOOL bCurApcEnable = 0;
    MI_BOOL bNewApcEnable = 0;
    MI_BOOL bCurAecEnable = 0;
    MI_BOOL bNewAecEnable = 0;
    MI_BOOL bApcInitSuccess = 1;
    MI_BOOL bAecInitSuccess = 1;

    MI_ASSERT("ai_api.c", 8517, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8517, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 8518, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8518, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 8519, pstVqeConfig != NULL);
    MI_ASSERT("ai_api.c", 8520, !(pstVqeConfig->s32WorkSampleRate != 8000 && pstVqeConfig->s32WorkSampleRate != 16000 && pstVqeConfig->s32WorkSampleRate != 32000 && pstVqeConfig->s32WorkSampleRate != 48000));
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8570, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8577, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_MONO:
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                u32ChnNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u32ChnNum = 2;
                break;
            default:
                u32ChnNum = 0;
                DBG_ERR(8583, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                break;
        }
        if (pstVqeConfig->u32ChnNum == 0 || pstVqeConfig->u32ChnNum > u32ChnNum)
        {
            DBG_ERR(8587, "Dev%d Chn%d illegal channel number[%d], sound mode channel number[%d]!!!\n", AiDevId, AiDevId, pstVqeConfig->u32ChnNum, u32ChnNum);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        }
        else if (pstVqeConfig->s32WorkSampleRate == 32000)
        {
            DBG_ERR(8594, "Dev%d Chn%d Vqe does not support 32K!!!\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        }
        else if (pstVqeConfig->bAecOpen == 1)
        {
            if (AiDevId == 2)
            {
                DBG_ERR(8604, "Dev%d Chn%d I2S RX dose not support AEC!!!\n", AiDevId, AiChn);
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
            else
            {
                if (pstVqeConfig->s32WorkSampleRate == 8000) goto out3;
                if (pstVqeConfig->s32WorkSampleRate == 16000) goto out3;
                DBG_ERR(8612, "Dev%d Chn%d Aec only supports 8/16K.\n", AiDevId, AiChn);
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
        }
        else
        {
out3:
            if (pstVqeConfig->bHpfOpen == 1)
            {
                if (pstVqeConfig->stHpfCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stHpfCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER)
                {
                    DBG_ERR(8626, "Dev%d Chn%d Hpf dose not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stHpfCfg.eMode);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
                else if (pstVqeConfig->stHpfCfg.eHpfFreq != E_MI_AUDIO_HPF_FREQ_80 && pstVqeConfig->stHpfCfg.eHpfFreq != E_MI_AUDIO_HPF_FREQ_120 && pstVqeConfig->stHpfCfg.eHpfFreq != E_MI_AUDIO_HPF_FREQ_150)
                {
                    DBG_ERR(8636, "Dev%d Chn%d Hpf frequency only supports 80/120/150Hz, current HpfFreq is [%d]Hz.\n", AiDevId, AiChn, pstVqeConfig->stHpfCfg.eHpfFreq);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
                else
                {
                    if (pstVqeConfig->s32WorkSampleRate == 8000) goto out4;
                    if (pstVqeConfig->s32WorkSampleRate == 16000) goto out4;
                    DBG_ERR(8644, "Dev%d Chn%d Hpf only supports 8/16K!!!\n", AiDevId, AiChn);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
            else
            {
out4:
                if (pstVqeConfig->bAnrOpen == 1)
                {
                    if (pstVqeConfig->stAnrCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stAnrCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER && pstVqeConfig->stAnrCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_MUSIC)
                    {
                        DBG_ERR(8657, "Dev%d Chn%d Anr not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stAnrCfg.eMode);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else
                    {
                        if (pstVqeConfig->stAnrCfg.eNrSpeed == E_MI_AUDIO_NR_SPEED_LOW) goto out5;
                        if (pstVqeConfig->stAnrCfg.eNrSpeed == E_MI_AUDIO_NR_SPEED_MID) goto out5;
                        if (pstVqeConfig->stAnrCfg.eNrSpeed == E_MI_AUDIO_NR_SPEED_HIGH) goto out5;
                        DBG_ERR(8667, "Dev%d Chn%d Anr speed only supports low/mid/high speed, current speed is [%d].\n", AiDevId, AiChn, pstVqeConfig->stAnrCfg.eNrSpeed);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                }
                else
                {
out5:
                    if (pstVqeConfig->bAgcOpen == 1 && pstVqeConfig->stAgcCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stAgcCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER && pstVqeConfig->stAgcCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_MUSIC)
                    {
                        DBG_ERR(8680, "Dev%d Chn%d Agc not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stAgcCfg.eMode);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else if (pstVqeConfig->bEqOpen == 1 && pstVqeConfig->stEqCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stEqCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER)
                    {
                        DBG_ERR(8694, "Dev%d Chn%d Eq not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stEqCfg.eMode);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate != pstVqeConfig->s32WorkSampleRate)
                    {
                        DBG_ERR(8706, "Dev%d Chn%d Vqe does not support to change sample rate.\nYou can reset sample rate after disable                 Vqe.\n", AiDevId, AiChn);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.u32ChnNum != pstVqeConfig->u32ChnNum)
                    {
                        DBG_ERR(8716, "Dev%d Chn%d Vqe does not support to change channel number.\nYou can reset sample rate after disable                 Vqe.\n", AiDevId, AiChn);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else
                    {
                        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                        {
                            case E_MI_AUDIO_SOUND_MODE_MONO:
                            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                                u16ChanlNum = 1;
                                break;
                            case E_MI_AUDIO_SOUND_MODE_STEREO:
                                u16ChanlNum = 2;
                                break;
                            default:
                                u16ChanlNum = 0;
                                DBG_ERR(8721, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                                break;
                        }
                        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
                        {
                            case E_MI_AUDIO_BIT_WIDTH_16:
                                u32BitWidthByte = 2;
                                break;
                            case E_MI_AUDIO_BIT_WIDTH_24:
                                u32BitWidthByte = 4;
                                break;
                            default:
                                u32BitWidthByte = 0;
                                DBG_ERR(8722, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
                                break;
                        }
                        u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
                        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
                        {
                            u32ChnStart = AiChn;
                            u32ChnEnd = AiChn + 1;
                        }
                        else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
                        {
                            u32ChnStart = 0;
                            u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
                        }
                        if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet == 0)
                        {
                            if (pstVqeConfig->s32WorkSampleRate != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAiIn, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8750, "Dev%d Chn%d failed to init src queue for Vqe Ai in.\n", AiDevId, u32ChnIdx);
                                        goto out10;
                                    }
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAoIn, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8758, "Dev%d Chn%d failed to init src queue for Vqe Ao in.\n", AiDevId, u32ChnIdx);
                                        goto out10;
                                    }
                                    s32Ret = _MI_AI_SrcInitForVqe(AiDevId, u32ChnIdx, pstVqeConfig->s32WorkSampleRate);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8765, "Dev%d Chn%d failed to init src lib for Vqe.\n", AiDevId, u32ChnIdx);
                                        goto out10;
                                    }
                                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bResampleEnableForVqe = 1;
                                }
                                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES_FOR_VQE, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, pstVqeConfig->s32WorkSampleRate);
                            }
                            if (pstVqeConfig->bAgcOpen != 0 || pstVqeConfig->bAnrOpen != 0 || pstVqeConfig->bEqOpen != 0 || pstVqeConfig->bHpfOpen != 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8788, "Dev%d Chn%d failed to init apc queue.\n", AiDevId, u32ChnIdx);
                                        goto out9;
                                    }
                                    s32Ret = _MI_AI_ApcInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8795, "Dev%d Chn%d failed to init apc lib.\n", AiDevId, u32ChnIdx);
                                        goto out9;
                                    }
                                    s32Ret = _MI_AI_ApcConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8802, "Dev%d Chn%d failed to config apc lib.\n", AiDevId, u32ChnIdx);
                                        goto out9;
                                    }
                                }
                                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE, pstVqeConfig->s32WorkSampleRate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                            }
                            if (pstVqeConfig->bAecOpen != 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8824, "Dev%d Chn%d failed to init aec queue.\n", AiDevId, u32ChnIdx);
                                        goto out8;
                                    }
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8832, "Dev%d Chn%d failed to init aec ref queue.\n", AiDevId, u32ChnIdx);
                                        goto out8;
                                    }
                                    s32Ret = _MI_AI_AecInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8839, "Dev%d Chn%d failed to init aec lib.\n", AiDevId, u32ChnIdx);
                                        goto out8;
                                    }
                                    s32Ret = _MI_AI_AecConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8846, "Dev%d Chn%d failed to config aec lib.\n", AiDevId, u32ChnIdx);
                                        goto out8;
                                    }
                                }
                                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC, pstVqeConfig->s32WorkSampleRate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                            }
                            memset(&stSetVqeAttr, 0, sizeof(MI_AI_SetVqeAttr_t));
                            stSetVqeAttr.AiDevId = AiDevId;
                            stSetVqeAttr.AiChn = AiChn;
                            stSetVqeAttr.AoChn = AoChn;
                            stSetVqeAttr.AoDevId = AoDevId;
                            memcpy(&stSetVqeAttr.stVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));
                            s32Ret = MI_SYSCALL(MI_AI_SET_VQE_ATTR, &stSetVqeAttr);
                            if (s32Ret != MI_SUCCESS)
                            {
                                DBG_ERR(8869, "Dev%d Chn%d failed to set impl vqe attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
                                goto out8;
                            }
                            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                            {
                                memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));
                            }
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet = 1;
                            goto out11;
out8:
                            if (pstVqeConfig->bAecOpen != 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8890, "Dev%d Chn%d failed to deinit aec queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8896, "Dev%d Chn%d failed to deinit aec ref queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8902, "Dev%d Chn%d failed to deinit aec lib.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
                            }
out9:
                            if (pstVqeConfig->bAgcOpen != 0 || pstVqeConfig->bAnrOpen != 0 || pstVqeConfig->bEqOpen != 0 || pstVqeConfig->bHpfOpen != 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8917, "Dev%d Chn%d failed to deinit apc queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8923, "Dev%d Chn%d failed to deinit apc lib.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
                            }
out10:
                            if (pstVqeConfig->s32WorkSampleRate != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAiIn);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8937, "Dev%d Chn%d failed to deinit src queue for Vqe Ai in.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAoIn);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8943, "Dev%d Chn%d failed to deinit src queue for Vqe Ao in.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_SrcDeinitForVqe(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8949, "Dev%d Chn%d failed to deinit src lib for Vqe.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe = 0;
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES_FOR_VQE);
                            }
                        }
                        else if (memcmp(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bHpfOpen, pstVqeConfig, 428) == 0)
                        {
                        }
                        else
                        {
                            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                            {
                                bCurApcEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bAgcOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bAnrOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bEqOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bHpfOpen != 0;
                                bNewApcEnable = pstVqeConfig->bAgcOpen != 0 || pstVqeConfig->bAnrOpen != 0 || pstVqeConfig->bEqOpen != 0 || pstVqeConfig->bHpfOpen != 0;
                                bCurAecEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bAecOpen;
                                bNewAecEnable = pstVqeConfig->bAecOpen;
                                if (bCurApcEnable == 0 && bNewApcEnable == 0)
                                {
                                }
                                else if (bCurApcEnable == 0 && bNewApcEnable == 1)
                                {
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8986, "Dev%d Chn%d failed to init apc queue.\n", AiDevId, u32ChnIdx);
                                        bApcInitSuccess = 0;
                                        break;
                                    }
                                    s32Ret = _MI_AI_ApcInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(8995, "Dev%d Chn%d failed to init apc lib.\n", AiDevId, u32ChnIdx);
                                        bApcInitSuccess = 0;
                                        break;
                                    }
                                    s32Ret = _MI_AI_ApcConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9004, "Dev%d Chn%d failed to config apc lib.\n", AiDevId, u32ChnIdx);
                                        bApcInitSuccess = 0;
                                        break;
                                    }
                                    _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE, pstVqeConfig->s32WorkSampleRate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                                }
                                else if (bCurApcEnable == 1 && bNewApcEnable == 0)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9022, "Dev%d Chn%d failed to deinit apc queue.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                    s32Ret = _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9030, "Dev%d Chn%d failed to deinit apc lib.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                    _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
                                }
                                else if (bCurApcEnable == 1 && bNewApcEnable == 1)
                                {
                                    s32Ret = _MI_AI_ApcConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9042, "Dev%d Chn%d failed to config apc lib.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                }
                                if (bCurAecEnable == 0 && bNewAecEnable == 0)
                                {
                                    continue;
                                }
                                if (bCurAecEnable == 0 && bNewAecEnable == 1)
                                {
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9059, "Dev%d Chn%d failed to init aec queue.\n", AiDevId, u32ChnIdx);
                                        bAecInitSuccess = 0;
                                        break;
                                    }
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9068, "Dev%d Chn%d failed to init aec ref queue.\n", AiDevId, u32ChnIdx);
                                        bAecInitSuccess = 0;
                                        break;
                                    }
                                    s32Ret = _MI_AI_AecInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9077, "Dev%d Chn%d failed to init aec lib.\n", AiDevId, u32ChnIdx);
                                        bAecInitSuccess = 0;
                                        break;
                                    }
                                    s32Ret = _MI_AI_AecConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9086, "Dev%d Chn%d failed to config aec lib.\n", AiDevId, u32ChnIdx);
                                        bAecInitSuccess = 0;
                                        break;
                                    }
                                    _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC, pstVqeConfig->s32WorkSampleRate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                                }
                                else if (bCurAecEnable == 1 && bNewAecEnable == 0)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9104, "Dev%d Chn%d failed to deinit aec queue.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9111, "Dev%d Chn%d failed to deinit aec ref queue.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                    s32Ret = _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9119, "Dev%d Chn%d failed to deinit aec lib.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                    _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
                                }
                                else if (bCurAecEnable == 1 && bNewAecEnable == 1)
                                {
                                    s32Ret = _MI_AI_AecConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9131, "Dev%d Chn%d failed to config aec lib.\n", AiDevId, u32ChnIdx);
                                        goto out11;
                                    }
                                }
                            }
                            if (bAecInitSuccess == 1 && bApcInitSuccess == 1)
                            {
                                memset(&stSetVqeAttr, 0, sizeof(MI_AI_SetVqeAttr_t));
                                stSetVqeAttr.AiDevId = AiDevId;
                                stSetVqeAttr.AiChn = AiChn;
                                stSetVqeAttr.AoChn = AoChn;
                                stSetVqeAttr.AoDevId = AoDevId;
                                memcpy(&stSetVqeAttr.stVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));
                                s32Ret = MI_SYSCALL(MI_AI_SET_VQE_ATTR, &stSetVqeAttr);
                                if (s32Ret != MI_SUCCESS)
                                {
                                    DBG_ERR(9149, "Dev%d Chn%d failed to set impl vqe attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
                                }
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));
                                }
                                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bVqeAttrSet = 1;
                            }
                            if (bApcInitSuccess == 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9170, "Dev%d Chn%d failed to deinit apc queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9177, "Dev%d Chn%d failed to deinit apc lib.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
                            }
                            if (bAecInitSuccess == 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9192, "Dev%d Chn%d failed to deinit aec queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9198, "Dev%d Chn%d failed to deinit aec ref queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(9205, "Dev%d Chn%d failed to deinit aec lib.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
                            }
                        }
                    }
                }
            }
        }
    }
out11:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 9230, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9230, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9231, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9231, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 9232, pstVqeConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9239, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstVqeConfig, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig, sizeof(MI_AI_VqeConfig_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableVqe_t stEnableVqe;
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 9279, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9279, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9280, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9280, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9288, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9295, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet != 1)
    {
        DBG_ERR(9302, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            u32ChnStart = AiChn;
            u32ChnEnd = AiChn + 1;
        }
        else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
        {
            u32ChnStart = 0;
            u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
        }
        memset(&stEnableVqe, 0, sizeof(MI_AI_EnableVqe_t));
        stEnableVqe.AiDevId = AiDevId;
        stEnableVqe.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_VQE, &stEnableVqe);
        if (s32Ret == MI_SUCCESS)
        {
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bVqeEnable = 1;
            }
        }
        else DBG_ERR(9339, "Dev%d Chn%d failed to enable vqe!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableVqe_t stDisableVqe;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 9367, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9367, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9368, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9368, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9376, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9383, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet != 1)
    {
        DBG_ERR(9390, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableVqe, 0, sizeof(MI_AI_DisableVqe_t));
        stDisableVqe.AiDevId = AiDevId;
        stDisableVqe.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_VQE, &stDisableVqe);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAiIn);
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAoIn);
                    _MI_AI_SrcDeinitForVqe(AiDevId, u32ChnIdx);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe = 0;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAgcOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAnrOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bEqOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bHpfOpen != 0)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
                    _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen == 1)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                    _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                }
                memset(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig, 0, sizeof(MI_AI_VqeConfig_t));
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bVqeEnable = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bVqeAttrSet = 0;
            }
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES_FOR_VQE);
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
        }
        else DBG_ERR(9458, "Dev%d Chn%d failed to disable vqe!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetAencAttr_t stSetAencAttr;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 9485, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9485, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9486, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9486, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 9487, pstAencConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G711A && pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G711U && pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G726)
    {
        DBG_ERR(9498, "Invalid AencType[%d], Dev[%d]Chn[%d]!!!\n", pstAencConfig->eAencType, AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9505, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9512, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable != 0)
    {
        DBG_ERR(9519, "Dev%d Chn%d has been enabled aenc.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else
    {
        memset(&stSetAencAttr, 0, sizeof(MI_AI_SetAencAttr_t));
        stSetAencAttr.AiChn = AiChn;
        stSetAencAttr.AiDevId = AiDevId;
        memcpy(&stSetAencAttr.stAencConfig, pstAencConfig, sizeof(MI_AI_AencConfig_t));
        s32Ret = MI_SYSCALL(MI_AI_SET_AENC_ATTR, &stSetAencAttr);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiAencConfig, pstAencConfig, sizeof(MI_AI_AencConfig_t));
            }
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet = 1;
        }
        else DBG_ERR(9555, "Dev%d Chn%d failed to set aenc attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 9577, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9577, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9578, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9578, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 9579, pstAencConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9586, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstAencConfig, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAencConfig, sizeof(MI_AI_AencConfig_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableAenc_t stEnableAenc;
    MI_AI_DisableAenc_t stDisableAenc;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;
    MI_AUDIO_SampleRate_e eSampleRate;

    MI_ASSERT("ai_api.c", 9623, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9623, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9624, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9624, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9632, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_WRN(9639, "Dev%d Chn%d is not enable\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet != 1)
    {
        DBG_WRN(9646, "Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_MONO:
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(9659, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                break;
        }
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                u32BitWidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                u32BitWidthByte = 4;
                break;
            default:
                u32BitWidthByte = 0;
                DBG_ERR(9660, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
                break;
        }
        u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
        memset(&stEnableAenc, 0, sizeof(MI_AI_EnableAenc_t));
        stEnableAenc.AiChn = AiChn;
        stEnableAenc.AiDevId = AiDevId;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_AENC, &stEnableAenc);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAencQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                    break;
                }
                s32Ret = _MI_AI_AencInit(AiDevId, u32ChnIdx);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(9694, "Dev%d Chn%d failed to call _MI_AI_AencInit!!!\n", AiDevId, AiChn);
                    bInitSuccess = 0;
                    break;
                }
            }
            if (bInitSuccess == 0)
            {
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAencQueue);
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle != NULL)
                    {
                        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle = NULL;
                    }
                }
            }
            else
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable = 1;
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable == 1)
                {
                    eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].eOutResampleRate;
                }
                else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
                {
                    eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
                }
                else
                {
                    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
                }
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_ENC, eSampleRate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
            }
        }
        else DBG_ERR(9737, "Dev%d Chn%d failed to enable aenc!!!\n error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    if (bInitSuccess == 0)
    {
        memset(&stDisableAenc, 0, sizeof(MI_AI_DisableAenc_t));
        stDisableAenc.AiChn = AiChn;
        stDisableAenc.AiDevId = AiDevId;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_AENC, &stDisableAenc);
        if (s32Err != 0)
        {
            DBG_ERR(9753, "Dev%d Chn%d failed to disable aenc!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableAenc_t stDisableAenc;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 9777, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9777, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9778, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9778, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9786, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_WRN(9793, "Dev%d Chn%d is not enable\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet != 1)
    {
        DBG_WRN(9800, "Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableAenc, 0, sizeof(MI_AI_DisableAenc_t));
        stDisableAenc.AiChn = AiChn;
        stDisableAenc.AiDevId = AiDevId;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_AENC, &stDisableAenc);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAencQueue);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle = NULL;
                }
            }
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_ENC);
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable = 0;
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 9862, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9862, _MI_AI_GetDevNumOfChip() > AiDevId);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 0)
    {
        DBG_ERR(9868, "Dev%d has been enable!!!\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        s32Ret = MI_SYSCALL(MI_AI_CLR_PUB_ATTR, &AiDevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9876, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;
    MI_S8 szAecAiInFilePath[256 + 16];
    MI_S8 szAecAoInFilePath[256 + 16];
    MI_S8 szVqeInFilePath[256 + 16];
    MI_S8 szVqeOutFilePath[256 + 16];
    MI_BOOL bOpen;

    MI_ASSERT("ai_api.c", 9900, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9900, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 9901, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9901, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 9902, pstSaveFileInfo != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable != 1)
    {
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == ((MI_U8)(pstSaveFileInfo->bCfg != 0)))
    {
        DBG_WRN(9915, "save file info function already %s.\n", _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg != 0 ? "enable" : "disable");
        s32Ret = 0;
    }
    else
    {
        memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo, pstSaveFileInfo, sizeof(MI_AUDIO_SaveFileInfo_t));
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = pstSaveFileInfo->bCfg != 0;
        if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            u32ChnIdx = AiChn;
            u32ChnCnt = u32ChnIdx + 1;
        }
        else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
        {
            u32ChnIdx = 0;
            u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
        }
        bOpen = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1;
        if (bOpen)
        {
            MI_U32 u32First = u32ChnIdx;

            while (u32ChnIdx < u32ChnCnt)
            {
                MI_U8 *subStr = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSaveFileInfo.szFilePath[0];
                snprintf(szAecAiInFilePath, sizeof(szAecAiInFilePath), "%s/aecAiIn%d.pcm", subStr, u32ChnIdx);
                snprintf(szAecAoInFilePath, sizeof(szAecAoInFilePath), "%s/aecAoIn%d.pcm", subStr, u32ChnIdx);
                snprintf(szVqeInFilePath, sizeof(szVqeInFilePath), "%s/vqeIn%d.pcm", subStr, u32ChnIdx);
                snprintf(szVqeOutFilePath, sizeof(szVqeOutFilePath), "%s/vqeOut%d.pcm", subStr, u32ChnIdx);
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr = fopen(szAecAiInFilePath, "w+");
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr = fopen(szAecAoInFilePath, "w+");
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr = fopen(szVqeInFilePath, "w+");
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr = fopen(szVqeOutFilePath, "w+");
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr == NULL || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr == NULL || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr == NULL || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr == NULL)
                {
                    DBG_ERR(9954, "Open files failed\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    /* close what is open, so that the next call can try again */
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = 0;
                    u32ChnCnt = u32ChnIdx + 1;
                    u32ChnIdx = u32First;
                    bOpen = 0;
                    break;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32FileSize = 0;
                u32ChnIdx++;
            }
        }
        if (!bOpen)
        {
            while (u32ChnIdx < u32ChnCnt)
            {
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr != NULL)
                {
                    fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAiInWr = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr != NULL)
                {
                    fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpAecAoInWr = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr != NULL)
                {
                    fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeInWr = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr != NULL)
                {
                    fclose(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].filpVqeOutWr = NULL;
                }
                u32ChnIdx++;
            }
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetVqeVolume_t stVqeVolume;

    MI_ASSERT("ai_api.c", 10015, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10015, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10016, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10016, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10023, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stVqeVolume, 0, sizeof(MI_AI_SetVqeVolume_t));
        stVqeVolume.AiDevId = AiDevId;
        stVqeVolume.AiChn = AiChn;
        stVqeVolume.s32VolumeDb = s32VolumeDb;
        s32Ret = MI_SYSCALL(MI_AI_SET_VQE_VOLUME, &stVqeVolume);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32VolumeDb = s32VolumeDb;
        }
        else DBG_ERR(10052, "Dev%d Chn%d failed to set vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 10066, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10066, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10067, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10067, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10068, ps32VolumeDb != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10075, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        *ps32VolumeDb = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32VolumeDb;
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_Init(void)
{
    return MI_SYSCALL_NULL(MI_AI_INIT);
}

MI_S32 MI_AI_DeInit(void)
{
    return MI_SYSCALL_NULL(MI_AI_DE_INIT);
}

MI_S32 MI_AI_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetAedAttr_t stSetAedAttr;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 10121, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10121, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10122, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10122, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10123, pstAedConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstAedConfig->eSensitivity > E_MI_AUDIO_AED_SEN_HIGH)
    {
        DBG_WRN(10147, "eSensitivity is invalid!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAedConfig->s32VadThresholdDb < -80 || pstAedConfig->s32VadThresholdDb > 0 || pstAedConfig->s32LsdThresholdDb < -80 || pstAedConfig->s32LsdThresholdDb > 0)
    {
        DBG_WRN(10159, "ThresholdDb is out of range!!!!ThresholdDb[%d,%d].\n", -80, 0);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAedConfig->s32OperatingPoint < -10 || pstAedConfig->s32OperatingPoint > 10)
    {
        DBG_WRN(10168, "Operating point is out of range!!!!Operating point[%d,%d].\n", -10, 10);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10175, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10182, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable != 0)
    {
        DBG_ERR(10189, "Dev%d Chn%d has been enabled aed.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else
    {
        stSetAedAttr.AiDevId = AiDevId;
        stSetAedAttr.AiChn = AiChn;
        memcpy(&stSetAedAttr.stAedConfig, pstAedConfig, sizeof(MI_AI_AedConfig_t));
        s32Ret = MI_SYSCALL(MI_AI_SET_AED_ATTR, &stSetAedAttr);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiAedConfig, pstAedConfig, sizeof(MI_AI_AedConfig_t));
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedAttrSet = 1;
            }
        }
        else DBG_ERR(10222, "Dev%d Chn%d failed to set aed attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 10244, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10244, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10245, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10245, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10246, pstAedConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10253, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstAedConfig, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAedConfig, sizeof(MI_AI_AedConfig_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableAed_t stEnableAed;
    MI_AI_DisableAed_t stDisableAed;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT("ai_api.c", 10290, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10290, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10291, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10291, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10300, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10307, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet != 1)
    {
        DBG_ERR(10314, "Dev%d Chn%d has not been set aed attr.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_MONO:
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(10327, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                break;
        }
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                u32BitWidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                u32BitWidthByte = 4;
                break;
            default:
                u32BitWidthByte = 0;
                DBG_ERR(10328, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
                break;
        }
        u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
        memset(&stEnableAed, 0, sizeof(MI_AI_EnableAed_t));
        stEnableAed.AiDevId = AiDevId;
        stEnableAed.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_AED, &stEnableAed);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAedQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                    break;
                }
                s32Ret = _MI_AI_AedInit(AiDevId, u32ChnIdx);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(10362, "Dev%d Chn%d failed to call _MI_AI_AedInit!!!\n", AiDevId, AiChn);
                    bInitSuccess = 0;
                    break;
                }
            }
            if (bInitSuccess == 0)
            {
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAedQueue);
                    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle != NULL)
                    {
                        if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit == NULL)
                        {
                            DBG_ERR(10378, "MI_AED_Uninit function pointer is NULL!!!\n");
                            s32Ret = MI_AI_ERR_NULL_PTR;
                            break;
                        }
                        _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle = NULL;
                    }
                }
            }
            else
            {
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_AED, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedEnable = 1;
                }
            }
        }
    }
    if (bInitSuccess == 0)
    {
        memset(&stDisableAed, 0, sizeof(MI_AI_DisableAed_t));
        stDisableAed.AiDevId = AiDevId;
        stDisableAed.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_AED, &stDisableAed);
        if (s32Err != 0)
        {
            DBG_ERR(10421, "Dev%d Chn%d failed to disable aed!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableAed_t stDisableAed;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnEnd = 0;

    MI_ASSERT("ai_api.c", 10445, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10445, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10446, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10446, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10455, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10462, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet != 1)
    {
        DBG_ERR(10469, "Dev%d Chn%d has not been set aed attribute.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableAed, 0, sizeof(MI_AI_DisableAed_t));
        stDisableAed.AiDevId = AiDevId;
        stDisableAed.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_AED, &stDisableAed);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                u32ChnStart = AiChn;
                u32ChnEnd = AiChn + 1;
            }
            else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
            {
                u32ChnStart = 0;
                u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAedQueue);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle != NULL)
                {
                    if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit == NULL)
                    {
                        DBG_ERR(10510, "MI_AED_Uninit function pointer is NULL!!!\n");
                        s32Ret = MI_AI_ERR_NULL_PTR;
                        goto out;
                    }
                    _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle = NULL;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedEnable = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedAttrSet = 0;
            }
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AED);
        }
        else DBG_ERR(10530, "Dev%d Chn%d failed to disable aed!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetAedResult(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedResult_t *pstAedResult)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 10552, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10552, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10553, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10553, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10554, pstAedResult != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10562, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10569, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet == 0)
    {
        DBG_ERR(10576, "Dev%d Chn%d Aed attr is not set!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable == 0)
    {
        DBG_ERR(10583, "Dev%d Chn%d Aed is not enable!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        pstAedResult->bAcousticEventDetected = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAcousticEventDetected;
        pstAedResult->bLoudSoundDetected = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bLoudSoundDetected;
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetExtAecChn_t stSetExtAecChn;

    MI_ASSERT("ai_api.c", 10610, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10610, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10611, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10611, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    if (AiAECSndChn < 0 || AiAECSndChn > 7 || AiAECSndChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
    {
        DBG_ERR(10619, "AiAECSndChn is invalid! AiAECSndChn = %u.\n", AiAECSndChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (AiAECSndChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt || AiChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
    {
        DBG_ERR(10627, "AiAECSndChn or AiChn is invalid!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO)
    {
        DBG_ERR(10634, "Ext Aec function only support mono mode!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10641, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 0)
    {
        DBG_ERR(10648, "Dev%d Chn%d is enable, not support Ext Aec!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else
    {
        stSetExtAecChn.AiDevId = AiDevId;
        stSetExtAecChn.AiChn = AiChn;
        stSetExtAecChn.AiAECSndChn = AiAECSndChn;
        s32Ret = MI_SYSCALL(MI_AI_SET_EXT_AEC_CHN, &stSetExtAecChn);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10660, "Dev%d Chn%d failed to set ext aec channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
        }
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetSslInitAttr_t stSetSslInitAttr;

    MI_ASSERT("ai_api.c", 10692, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10692, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10693, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10693, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10694, pstSslInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstSslInitAttr->u32MicDistance == 0)
    {
        DBG_ERR(10718, "SSL: Dev%d Chn%d mic distance is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10725, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10732, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable != 0)
    {
        DBG_ERR(10739, "Dev%d Chn%d has been enabled ssl.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else
    {
        memset(&stSetSslInitAttr, 0, sizeof(MI_AI_SetSslInitAttr_t));
        stSetSslInitAttr.AiDevId = AiDevId;
        stSetSslInitAttr.AiChn = AiChn;
        memcpy(&stSetSslInitAttr.stSslInitAttr, pstSslInitAttr, sizeof(MI_AI_SslInitAttr_t));
        s32Ret = MI_SYSCALL(MI_AI_SET_SSL_INIT_ATTR, &stSetSslInitAttr);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet = 1;
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr, pstSslInitAttr, sizeof(MI_AI_SslInitAttr_t));
        }
        else DBG_ERR(10757, "Dev%d Chn%d failed to set ssl init attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 10780, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10780, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10781, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10781, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10782, pstSslInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10789, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstSslInitAttr, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr, sizeof(MI_AI_SslInitAttr_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetSslConfigAttr_t stSetSslConfigAttr;
    AudioSslConfig stAudioSslConfig;
    SSL_HANDLE handle;

    MI_ASSERT("ai_api.c", 10830, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10830, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10831, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10831, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10832, pstSslConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if ((pstSslConfigAttr->s32DirectionFrameNum % 50) != 0 || pstSslConfigAttr->s32DirectionFrameNum == 0)
    {
        DBG_ERR(10857, "SSL: illeagl direction frame num!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10864, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10871, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stSetSslConfigAttr, 0, sizeof(MI_AI_SetSslConfigAttr_t));
        stSetSslConfigAttr.AiDevId = AiDevId;
        stSetSslConfigAttr.AiChn = AiChn;
        memcpy(&stSetSslConfigAttr.stSslConfigAttr, pstSslConfigAttr, sizeof(MI_AI_SslConfigAttr_t));
        s32Ret = MI_SYSCALL(MI_AI_SET_SSL_CONFIG_ATTR, &stSetSslConfigAttr);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet = 1;
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr, pstSslConfigAttr, sizeof(MI_AI_SslConfigAttr_t));
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable == 1)
            {
                if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config != NULL)
                {
                    memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
                    stAudioSslConfig.temperature = pstSslConfigAttr->s32Temperature;
                    stAudioSslConfig.noise_gate_dbfs = pstSslConfigAttr->s32NoiseGateDbfs;
                    stAudioSslConfig.direction_frame_num = pstSslConfigAttr->s32DirectionFrameNum;
                    handle = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, &stAudioSslConfig);
                    if (handle == NULL)
                    {
                        DBG_ERR(10909, "SSL: failed to set config attr!!!\n");
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                }
                else
                {
                    DBG_ERR(10917, "IaaSsl_Config function pointer is NULL!!!\n");
                    s32Ret = MI_AI_ERR_NULL_PTR;
                }
            }
        }
        else DBG_ERR(10926, "Dev%d Chn%d failed to set ssl config attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioSslConfig stAudioSslConfig;

    MI_ASSERT("ai_api.c", 10952, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10952, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 10953, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10953, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 10954, pstSslConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10962, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable == 1)
    {
        if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Config == NULL)
        {
            DBG_ERR(10973, "IaaSsl_Get_Config function pointer is NULL!!!\n");
            s32Ret = MI_AI_ERR_NULL_PTR;
        }
        else
        {
            memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
            s32Ret = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Get_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, &stAudioSslConfig);
            if (s32Ret == MI_SUCCESS)
            {
                memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr, &stAudioSslConfig, sizeof(MI_AI_SslConfigAttr_t));
                goto out;
            }
            DBG_ERR(10996, "SSL: failed to get config attr!!!\n");
            s32Ret = MI_AI_ERR_SSL_ERR;
        }
    }
    else
    {
out:
        memcpy(pstSslConfigAttr, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr, sizeof(MI_AI_SslConfigAttr_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableSsl_t stEnableSsl;
    MI_AI_DisableSsl_t stDisableSsl;
    MI_BOOL bInitSuccess = 1;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_S32 s32Err = 0;

    MI_ASSERT("ai_api.c", 11033, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11033, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11034, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11034, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(11043, "SSL: only support stereo sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11050, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11057, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet != 1)
    {
        DBG_ERR(11064, "SSL: Dev%d Chn%d has not been set ssl init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet != 1)
    {
        DBG_ERR(11071, "SSL: Dev%d Chn%d has not been set ssl config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_MONO:
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(11083, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                break;
        }
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                u32BitWidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                u32BitWidthByte = 4;
                break;
            default:
                u32BitWidthByte = 0;
                DBG_ERR(11084, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
                break;
        }
        u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
        memset(&stEnableSsl, 0, sizeof(MI_AI_EnableSsl_t));
        stEnableSsl.AiDevId = AiDevId;
        stEnableSsl.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_SSL, &stEnableSsl);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
            if (s32Ret != MI_SUCCESS)
            {
                bInitSuccess = 0;
            }
            else
            {
                s32Ret = _MI_AI_SslInit(AiDevId, AiChn);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                }
            }
            if (bInitSuccess == 0)
            {
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslQueue);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle != NULL)
                {
                    if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Free == NULL)
                    {
                        DBG_ERR(11120, "IaaSsl_Free function pointer is NULL!!!\n");
                        s32Ret = MI_AI_ERR_NULL_PTR;
                        goto out3;
                    }
                    s32Ret = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(11137, "IaaSsl_Free FAIL !!!!!!!!!!!!!!!!\n");
                        s32Ret = MI_AI_ERR_SSL_ERR;
                        goto out3;
                    }
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf = NULL;
                    goto out3;
                }
            }
            else
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable = 1;
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_SSL, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
            }
        }
        else DBG_ERR(11168, "Dev%d Chn%d failed to enable ssl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
out3:
    if (bInitSuccess == 0)
    {
        memset(&stDisableSsl, 0, sizeof(MI_AI_DisableSsl_t));
        stDisableSsl.AiDevId = AiDevId;
        stDisableSsl.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_SSL, &stDisableSsl);
        if (s32Err != 0)
        {
            DBG_ERR(11184, "Dev%d Chn%d failed to disable ssl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DisableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableSsl_t stDisableSsl;

    MI_ASSERT("ai_api.c", 11207, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11207, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11208, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11208, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11216, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11223, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable != 1)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableSsl, 0, sizeof(MI_AI_DisableSsl_t));
        stDisableSsl.AiDevId = AiDevId;
        stDisableSsl.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_SSL, &stDisableSsl);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslQueue);
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle != NULL)
            {
                if (_gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Free != NULL)
                {
                    s32Ret = _gastAiDevInfoUsr[AiDevId].stSslLibInfo.IaaSsl_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(11258, "IaaSsl_Free FAIL !!!!!!!!!!!!!!!!\n");
                        s32Ret = MI_AI_ERR_SSL_ERR;
                    }
                    else
                    {
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle = NULL;
                        goto out;
                    }
                }
                else
                {
                    DBG_ERR(11270, "IaaSsl_Free function pointer is NULL!!!\n");
                    s32Ret = MI_AI_ERR_NULL_PTR;
                }
            }
            else
            {
out:
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf = NULL;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32SslFrameIndex = 0;
                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_SSL);
            }
        }
        else DBG_ERR(11293, "Dev%d Chn%d failed to disable ssl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetSslDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32SslDoa)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 11315, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11315, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11316, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11316, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 11317, ps32SslDoa != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11325, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11332, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet != 1)
    {
        DBG_ERR(11339, "SSL: Dev%d Chn%d has not been set ssl init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet != 1)
    {
        DBG_ERR(11346, "SSL: Dev%d Chn%d has not been set ssl config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable != 1)
    {
        DBG_ERR(11353, "Dev%d Chn%d has not been enabled ssl.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        *ps32SslDoa = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32SslDoa;
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetBfInitAttr_t stSetBfInitAttr;

    MI_ASSERT("ai_api.c", 11392, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11392, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11393, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11393, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 11394, pstBfInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstBfInitAttr->u32MicDistance == 0)
    {
        DBG_ERR(11418, "BF: Dev%d Chn%d mic distance is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstBfInitAttr->u32ChanCnt != 2)
    {
        DBG_ERR(11425, "BF: Dev%d Chn%d channel count is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11432, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11439, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stSetBfInitAttr, 0, sizeof(MI_AI_SetBfInitAttr_t));
        stSetBfInitAttr.AiDevId = AiDevId;
        stSetBfInitAttr.AiChn = AiChn;
        memcpy(&stSetBfInitAttr.stBfInitAttr, pstBfInitAttr, sizeof(MI_AI_BfInitAttr_t));
        s32Ret = MI_SYSCALL(MI_AI_SET_BF_INIT_ATTR, &stSetBfInitAttr);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfInitAttrSet = 1;
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfInitAttr, pstBfInitAttr, sizeof(MI_AI_BfInitAttr_t));
        }
        else DBG_ERR(11458, "Dev%d Chn%d failed to set bf init attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 11481, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11481, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11482, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11482, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 11483, pstBfInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11490, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstBfInitAttr, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfInitAttr, sizeof(MI_AI_BfInitAttr_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetBfConfigAttr_t stSetBfConfigAttr;
    AudioBfConfig stAudioBfConfig;
    BF_HANDLE handle;

    MI_ASSERT("ai_api.c", 11530, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11530, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11531, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11531, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 11532, pstBfConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstBfConfigAttr->s32NoiseSupressionMode < 0 || pstBfConfigAttr->s32NoiseSupressionMode > 15)
    {
        DBG_ERR(11557, "BF: Dev%d Chn%d noise supression mode is illegal!!! It must be (0 ~ 15).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstBfConfigAttr->s32NoiseEstimation != 0 && pstBfConfigAttr->s32NoiseEstimation != 1)
    {
        DBG_ERR(11564, "BF: Dev%d Chn%d noise estimation is illegal!!! It must be (0 ~ 1).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstBfConfigAttr->outputGain < 0 || pstBfConfigAttr->outputGain > (1.000000e+00f))
    {
        DBG_ERR(11572, "BF: Dev%d Chn%d output gain is illegal!!! It must be (0.0 ~ 1.0).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11580, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11587, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stSetBfConfigAttr, 0, sizeof(MI_AI_SetBfConfigAttr_t));
        stSetBfConfigAttr.AiDevId = AiDevId;
        stSetBfConfigAttr.AiChn = AiChn;
        stSetBfConfigAttr.u8Den = 100;
        stSetBfConfigAttr.u8Num = (MI_U8)(unsigned int)(pstBfConfigAttr->outputGain * 100.0f);
        memcpy(&stSetBfConfigAttr.stBfConfigAttr.s32Temperature, pstBfConfigAttr, 12);
        s32Ret = MI_SYSCALL(MI_AI_SET_BF_CONFIG_ATTR, &stSetBfConfigAttr);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet = 1;
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr, pstBfConfigAttr, sizeof(MI_AI_BfConfigAttr_t));
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
            {
                if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Config != NULL)
                {
                    memset(&stAudioBfConfig, 0, sizeof(AudioBfConfig));
                    stAudioBfConfig.noise_estimation = pstBfConfigAttr->s32NoiseEstimation;
                    stAudioBfConfig.noise_gate_dbfs = pstBfConfigAttr->s32NoiseGateDbfs;
                    stAudioBfConfig.noise_supression_mode = pstBfConfigAttr->s32NoiseSupressionMode;
                    stAudioBfConfig.output_gain = pstBfConfigAttr->outputGain;
                    stAudioBfConfig.temperature = pstBfConfigAttr->s32Temperature;
                    handle = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle, &stAudioBfConfig);
                    if (handle == NULL)
                    {
                        DBG_ERR(11629, "BF: failed to set config attr!!!\n");
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                }
                else
                {
                    DBG_ERR(11637, "IaaBf_Config function pointer is NULL!!!\n");
                    s32Ret = MI_AI_ERR_NULL_PTR;
                }
            }
        }
        else DBG_ERR(11646, "Dev%d Chn%d failed to set bf config attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioBfConfig stAudioBfConfig;

    MI_ASSERT("ai_api.c", 11673, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11673, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11674, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11674, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    MI_ASSERT("ai_api.c", 11675, pstBfConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11682, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Get_Config == NULL)
        {
            DBG_ERR(11693, "IaaBf_Get_Config function pointer is NULL!!!\n");
            s32Ret = MI_AI_ERR_NULL_PTR;
        }
        else
        {
            memset(&stAudioBfConfig, 0, sizeof(AudioBfConfig));
            s32Ret = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Get_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle, &stAudioBfConfig);
            if (s32Ret == MI_SUCCESS)
            {
                memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr, &stAudioBfConfig, sizeof(MI_AI_BfConfigAttr_t));
                goto out;
            }
            DBG_ERR(11717, "BF: failed to get config attr!!!\n");
            s32Ret = MI_AI_ERR_BF_ERR;
        }
    }
    else
    {
out:
        memcpy(pstBfConfigAttr, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr, sizeof(MI_AI_BfConfigAttr_t));
    }
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_EnableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableBf_t stEnableBf;
    MI_AI_DisableBf_t stDisableBf;
    MI_BOOL bInitSuccess = 1;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U32 u32BitWidthByte;
    MI_S32 s32Err = 0;
    MI_AUDIO_SampleRate_e eSampleRate;

    MI_ASSERT("ai_api.c", 11755, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11755, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11756, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11756, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(11765, "Bf: only support stereo sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11772, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11779, "BF: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfInitAttrSet != 1)
    {
        DBG_ERR(11786, "BF: Dev%d Chn%d has not been set bf init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet != 1)
    {
        DBG_ERR(11793, "Bf: Dev%d Chn%d has not been set bf config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_MONO:
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(11805, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
                break;
        }
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                u32BitWidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                u32BitWidthByte = 4;
                break;
            default:
                u32BitWidthByte = 0;
                DBG_ERR(11806, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
                break;
        }
        u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
        memset(&stEnableBf, 0, sizeof(MI_AI_EnableBf_t));
        stEnableBf.AiDevId = AiDevId;
        stEnableBf.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_ENABLE_BF, &stEnableBf);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
            if (s32Ret != MI_SUCCESS)
            {
                bInitSuccess = 0;
            }
            else
            {
                s32Ret = _MI_AI_BfInit(AiDevId, AiChn);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                }
            }
            if (bInitSuccess == 0)
            {
                _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfQueue);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle != NULL)
                {
                    if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Free == NULL)
                    {
                        DBG_ERR(11842, "IaaBf_Free function pointer is NULL!!!\n");
                        s32Ret = MI_AI_ERR_NULL_PTR;
                        goto out3;
                    }
                    s32Ret = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(11859, "IaaBf_Free FAIL !!!!!!!!!!!!!!!!\n");
                        s32Ret = MI_AI_ERR_BF_ERR;
                        goto out3;
                    }
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf = NULL;
                    goto out3;
                }
            }
            else
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable = 1;
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiDevId].bResampleEnableForVqe == 1)
                {
                    eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
                }
                else
                {
                    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
                }
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_BF, eSampleRate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
            }
        }
        else DBG_ERR(11901, "Dev%d Chn%d failed to enable bf!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
out3:
    if (bInitSuccess == 0)
    {
        memset(&stDisableBf, 0, sizeof(MI_AI_DisableBf_t));
        stDisableBf.AiDevId = AiDevId;
        stDisableBf.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_BF, &stDisableBf);
        if (s32Err != 0)
        {
            DBG_ERR(11917, "Dev%d Chn%d failed to disable bf!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
        }
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_DisableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableBf_t stDisableBf;

    MI_ASSERT("ai_api.c", 11940, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 11940, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 11941, AiChn >= 0);
    MI_ASSERT("ai_api.c", 11941, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(11949, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(11956, "BF: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable != 1)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableBf, 0, sizeof(MI_AI_DisableBf_t));
        stDisableBf.AiDevId = AiDevId;
        stDisableBf.AiChn = AiChn;
        s32Ret = MI_SYSCALL(MI_AI_DISABLE_BF, &stDisableBf);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfQueue);
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle != NULL)
            {
                if (_gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Free != NULL)
                {
                    s32Ret = _gastAiDevInfoUsr[AiDevId].stBfLibInfo.IaaBf_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(11992, "IaaBf_Free FAIL !!!!!!!!!!!!!!!!\n");
                        s32Ret = MI_AI_ERR_BF_ERR;
                    }
                    else
                    {
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle = NULL;
                        goto out;
                    }
                }
                else
                {
                    DBG_ERR(12004, "IaaBf_Free function pointer is NULL!!!\n");
                    s32Ret = MI_AI_ERR_NULL_PTR;
                }
            }
            else
            {
out:
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf = NULL;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfInitAttrSet = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSetBfDoa = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32BfDoa = 0;
                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_BF);
            }
        }
        else DBG_ERR(12029, "Dev%d Chn%d failed to disable bf!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetBfAngle(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfAngle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetBfDoa_t stSetBfDoa;

    MI_ASSERT("ai_api.c", 12068, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 12068, _MI_AI_GetDevNumOfChip() > AiDevId);
    MI_ASSERT("ai_api.c", 12069, AiChn >= 0);
    MI_ASSERT("ai_api.c", 12069, AiChn < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt);
    if (s32BfAngle < -180 || s32BfAngle > 180)
    {
        DBG_ERR(12073, "s32BfDoa[%d] only supports -180~180 currently.\n", s32BfAngle);
        return MI_AI_ERR_NOT_SUPPORT;
    }
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(12085, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(12092, "Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stSetBfDoa, 0, sizeof(MI_AI_SetBfDoa_t));
        stSetBfDoa.AiDevId = AiDevId;
        stSetBfDoa.AiChn = AiChn;
        stSetBfDoa.s32BfDoa = s32BfAngle;
        s32Ret = MI_SYSCALL(MI_AI_SET_BF_ANGLE, &stSetBfDoa);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSetBfDoa = 1;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32BfDoa = s32BfAngle;
        }
        else DBG_ERR(12110, "Dev%d Chn%d failed to set bf doa!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_MuteChn_t stMuteChn;

    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    memset(&stMuteChn, 0, sizeof(MI_AI_MuteChn_t));
    stMuteChn.AiDevId = AiDevId;
    stMuteChn.AiChn = AiChn;
    stMuteChn.bMute = bMute;
    s32Ret = MI_SYSCALL(MI_AI_SET_MUTE, &stMuteChn);
    if (s32Ret == MI_SUCCESS)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute = bMute;
    }
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    *pbMute = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute;
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    return s32Ret;
}

MI_S32 MI_AI_InitDev(MI_AI_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_AI_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
