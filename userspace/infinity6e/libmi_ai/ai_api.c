#define MI_MODULE_NAME "ai"

#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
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
#include "mi_sys.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "ai_ioctl.h"

extern int G711Encoder(short *pcm_buf, unsigned char *g711_buf, int num, int mode) __attribute__((weak));
extern int IaaAec_Config(AEC_HANDLE handle, AudioAecConfig *aec_config) __attribute__((weak));
extern int IaaAec_Free(AEC_HANDLE handle) __attribute__((weak));
extern unsigned int IaaAec_GetBufferSize(void) __attribute__((weak));
extern AEC_HANDLE IaaAec_Init(char *working_buffer_address, AudioAecInit *aec_init) __attribute__((weak));
extern int IaaAec_Run(AEC_HANDLE handle, short *pss_audio_near_end, short *pss_audio_far_end) __attribute__((weak));
extern unsigned int IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr_config, AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, void *vad_config, void *dr_config, AudioAgcConfig *agc_config) __attribute__((weak));
extern void IaaApc_Free(APC_HANDLE handle) __attribute__((weak));
extern unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *buffer_config) __attribute__((weak));
extern APC_HANDLE IaaApc_Init(char *const working_buffer_address, AudioProcessInit *audio_process_init, AudioApcBufferConfig *buffer_config) __attribute__((weak));
extern int IaaApc_Run(APC_HANDLE handle, short *pss_audio_in) __attribute__((weak));
extern BF_HANDLE IaaBf_Config(BF_HANDLE handle, AudioBfConfig *bf_config) __attribute__((weak));
extern int IaaBf_Free(BF_HANDLE handle) __attribute__((weak));
extern unsigned int IaaBf_GetBufferSize(void) __attribute__((weak));
extern int IaaBf_Get_Config(BF_HANDLE handle, AudioBfConfig *bf_config) __attribute__((weak));
extern BF_HANDLE IaaBf_Init(char *working_buffer, AudioBfInit *bf_init) __attribute__((weak));
extern int IaaBf_Run(BF_HANDLE handle, short *microphone_input, int *steering_angle) __attribute__((weak));
extern unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode) __attribute__((weak));
extern SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct) __attribute__((weak));
extern int IaaSrc_Release(SRC_HANDLE handle) __attribute__((weak));
extern int IaaSrc_Run(SRC_HANDLE handle, short *audioInput, short *audioOutput, int point_number) __attribute__((weak));
extern SSL_HANDLE IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config) __attribute__((weak));
extern int IaaSsl_Free(SSL_HANDLE handle) __attribute__((weak));
extern unsigned int IaaSsl_GetBufferSize(void) __attribute__((weak));
extern int IaaSsl_Get_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config) __attribute__((weak));
extern int IaaSsl_Get_Direction(SSL_HANDLE handle) __attribute__((weak));
extern SSL_HANDLE IaaSsl_Init(char *working_buffer, AudioSslInit *ssl_init) __attribute__((weak));
extern SSL_HANDLE IaaSsl_Reset(SSL_HANDLE handle, AudioSslInit *ssl_init) __attribute__((weak));
extern int IaaSsl_Run(SSL_HANDLE handle, short *microphone_input) __attribute__((weak));
extern MI_AED_RET MI_AED_GetLsdResult(MI_AED_HANDLE handle) __attribute__((weak));
extern MI_AED_RET MI_AED_GetResult(MI_AED_HANDLE handle) __attribute__((weak));
extern MI_AED_HANDLE MI_AED_Init(AedParams *aed_params, int *point_number) __attribute__((weak));
extern MI_AED_RET MI_AED_Run(MI_AED_HANDLE handle, short *audio_input) __attribute__((weak));
extern MI_AED_RET MI_AED_RunLsd(MI_AED_HANDLE handle, short *audio_input, int agc_gain) __attribute__((weak));
extern MI_AED_RET MI_AED_SetLsdThreshold(MI_AED_HANDLE handle, int threshold_db) __attribute__((weak));
extern MI_AED_RET MI_AED_SetOperatingPoint(MI_AED_HANDLE handle, int operating_point) __attribute__((weak));
extern MI_AED_RET MI_AED_SetSensitivity(MI_AED_HANDLE handle, AedSensitivity sensitivity) __attribute__((weak));
extern MI_AED_RET MI_AED_SetVadThreshold(MI_AED_HANDLE handle, int threshold_db) __attribute__((weak));
extern MI_AED_RET MI_AED_Uninit(MI_AED_HANDLE handle) __attribute__((weak));
extern int g726_encode(stG726State_t *s, unsigned char *g726_data, const short *amp, int len) __attribute__((weak));
extern stG726State_t *g726_init(stG726State_t *s, int bit_rate) __attribute__((weak));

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
        if (_gastAiDevInfoUsr[s32DevIdIdx].bDevEnable != 0)
        {
            if (_gastAiDevInfoUsr[s32DevIdIdx].bDevAttrSet != 0)
            {
                break;
            }
        }
    }
    if (s32DevIdIdx == 6)
    {
        return 0;
    }
    DBG_WRN(966, "AiDevId[%d] is enable!!!", s32DevIdIdx);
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
            DBG_ERR(982, "Can not get AI dev num of this chip!!!\n");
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
    snprintf(tmpDumpFileName, 511, "%s/MI_AI_Dev%dChn%d_%dK_%s.pcm", path, AiDevId, AiChn, eWorkSampleRate / 1000, tail);
    pFile = fopen(tmpDumpFileName, "w+");
    if (pFile == NULL)
    {
        DBG_ERR(1052, "open file[%s] failed!!!\n", tmpDumpFileName);
    }
    return pFile;
}

static MI_S32 _MI_AI_OpenDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type, MI_AUDIO_SampleRate_e eInSampleRate, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;
    char *pEnvValue = NULL;

    MI_ASSERT("ai_api.c", 1067, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1067, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 1068, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1068, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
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
            DBG_ERR(1135, "dump type error!!!\n");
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
                        if (_gastPcmData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1171, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] Src \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_AEC:
                        _gastAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "AecAiIn", eInSampleRate);
                        _gastAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "AecAoIn", eInSampleRate);
                        _gastAecOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "AecOut", eInSampleRate);
                        if (_gastAecAiInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1186, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecAiIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastAecAoInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1191, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecAoIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastAecOutData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1196, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_VQE:
                        _gastVqeInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "VqeIn", eInSampleRate);
                        _gastVqeOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "VqeOut", eInSampleRate);
                        if (_gastVqeInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1209, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] VqeIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastVqeOutData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1214, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] VqeOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_RES:
                        _gastResInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResIn", eInSampleRate);
                        _gastResOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResOut", eOutSampleRate);
                        if (_gastResInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1228, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResOutData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1233, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_ENC:
                        _gastEncInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "EncIn", eInSampleRate);
                        if (_gastEncInData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1248, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] EncIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_CHN:
                        _gastChnData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ChnOut", eInSampleRate);
                        if (_gastChnData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1265, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ChnOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_AED:
                        _gastAedData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "Aed", eInSampleRate);
                        if (_gastAedData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1276, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] Aed \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_SSL:
                        _gastSslData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "Ssl", eInSampleRate);
                        if (_gastSslData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1287, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] Ssl \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_BF:
                        _gastBfInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "BfIn", eInSampleRate);
                        _gastBfOutData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "BfOut", eInSampleRate);
                        if (_gastBfInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1301, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] BfIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastBfOutData[u32ChnIdx] != NULL)
                        {
                            break;
                        }
                        DBG_ERR(1306, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] BfOut \n", AiDevId, u32ChnIdx, pEnvValue);
                        break;
                    case MI_AI_DUMP_RES_FOR_VQE:
                        _gastResInForAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResInForAecAiIn", eInSampleRate);
                        _gastResOutForAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResOutForAecAiOut", eOutSampleRate);
                        _gastResInForAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResInForAecAoIn", eInSampleRate);
                        _gastResOutForAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(pEnvValue, AiDevId, u32ChnIdx, "ResOutForAecAoOut", eOutSampleRate);
                        if (_gastResInForAecAiInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1327, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResInAiIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResOutForAecAiInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1332, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOutAiIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResInForAecAoInData[u32ChnIdx] == NULL)
                        {
                            DBG_ERR(1337, "Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResInAoIn \n", AiDevId, u32ChnIdx, pEnvValue);
                        }
                        if (_gastResOutForAecAoInData[u32ChnIdx] == NULL && _MI_PRINT_GetDebugLevel("ai") != 0)
                        {
                            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 1342);
                            printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOutAoIn \n", AiDevId, u32ChnIdx, pEnvValue);
                            printf("\033[0m");
                            break;
                            break;
                            break;
                            break;
                            break;
                            break;
                            break;
                            break;
                            break;
                            break;
                        }
                    default:
                        break;
                }
                u32ChnIdx++;
            }
        }
        else DBG_ERR(1352, "Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
    }
    return 0;
}

static MI_S32 _MI_AI_CloseDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type)
{
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;

    MI_ASSERT("ai_api.c", 1364, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1364, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 1365, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1365, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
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
                if (_gastPcmData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastPcmData[u32ChnIdx]);
                _gastPcmData[u32ChnIdx] = NULL;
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
                if (_gastAecOutData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastAecOutData[u32ChnIdx]);
                _gastAecOutData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_VQE:
                if (_gastVqeInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastVqeInData[u32ChnIdx]);
                    _gastVqeInData[u32ChnIdx] = NULL;
                }
                if (_gastVqeOutData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastVqeOutData[u32ChnIdx]);
                _gastVqeOutData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_RES:
                if (_gastResInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastResInData[u32ChnIdx]);
                    _gastResInData[u32ChnIdx] = NULL;
                }
                if (_gastResOutData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastResOutData[u32ChnIdx]);
                _gastResOutData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_ENC:
                if (_gastEncInData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastEncInData[u32ChnIdx]);
                _gastEncInData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_CHN:
                if (_gastChnData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastChnData[u32ChnIdx]);
                _gastChnData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_AED:
                if (_gastAedData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastAedData[u32ChnIdx]);
                _gastAedData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_SSL:
                if (_gastSslData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastSslData[u32ChnIdx]);
                _gastSslData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_BF:
                if (_gastBfInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastBfInData[u32ChnIdx]);
                    _gastBfInData[u32ChnIdx] = NULL;
                }
                if (_gastBfOutData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastBfOutData[u32ChnIdx]);
                _gastBfOutData[u32ChnIdx] = NULL;
                break;
            case MI_AI_DUMP_RES_FOR_VQE:
                if (_gastResInForAecAiInData[u32ChnIdx] != NULL)
                {
                    fclose(_gastResInForAecAiInData[u32ChnIdx]);
                    _gastResInForAecAiInData[u32ChnIdx] = NULL;
                }
                if (_gastResOutForAecAiInData[u32ChnIdx] == NULL)
                {
                    break;
                }
                fclose(_gastResOutForAecAiInData[u32ChnIdx]);
                _gastResOutForAecAiInData[u32ChnIdx] = NULL;
                break;
            default:
                DBG_ERR(1528, "dump type error!!!\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
        }
        u32ChnIdx++;
    }
    return 0;
}

static MI_S32 _MI_AI_QueueInit(_MI_AI_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
    MI_ASSERT("ai_api.c", 1540, pstQueue != NULL);
    if (s32Size <= 0)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstQueue->pu8Buff = CamOsMemAlloc(s32Size);
    MI_ASSERT("ai_api.c", 1548, pstQueue->pu8Buff != NULL);
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    pstQueue->s32Max = s32Size;
    return 0;
}

static MI_S32 _MI_AI_QueueClear(_MI_AI_QueueInfo_t *pstQueue)
{
    MI_ASSERT("ai_api.c", 1559, pstQueue != NULL);
    MI_ASSERT("ai_api.c", 1560, pstQueue->pu8Buff != NULL);
    memset(pstQueue->pu8Buff, 0, pstQueue->s32Max);
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    return 0;
}

static MI_S32 _MI_AI_QueueDeinit(_MI_AI_QueueInfo_t *pstQueue)
{
    MI_ASSERT("ai_api.c", 1571, pstQueue != NULL);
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

    MI_ASSERT("ai_api.c", 1591, pstQueue != NULL);
    MI_ASSERT("ai_api.c", 1592, pstQueue->pu8Buff != NULL);
    MI_ASSERT("ai_api.c", 1593, pu8InputBuff != NULL);
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size + s32Size;
    if (s32Tmp > pstQueue->s32Max)
    {
        DBG_WRN(1603, "Queue has not enough space\n");
        DBG_WRN(1604, "Input Size:%d, Max Size:%d,Remain Size:%d\n", s32Size, pstQueue->s32Max, pstQueue->s32Max - pstQueue->s32Size);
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

    MI_ASSERT("ai_api.c", 1629, pstQueue != NULL);
    MI_ASSERT("ai_api.c", 1630, pstQueue->pu8Buff != NULL);
    MI_ASSERT("ai_api.c", 1631, pu8OutputBuff != NULL);
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size - s32Size;
    if (s32Tmp < 0)
    {
        DBG_WRN(1641, "Queue has not enough data\n");
        DBG_WRN(1642, "Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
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
    MI_ASSERT("ai_api.c", 1668, !(eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInResampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    MI_ASSERT("ai_api.c", 1669, !(eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000));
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
            DBG_ERR(1688, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
            DBG_ERR(1707, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
            DBG_ERR(1726, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
            DBG_ERR(1745, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
        default:
            DBG_ERR(1752, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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

    MI_ASSERT("ai_api.c", 1767, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1767, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 1768, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1768, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 1769, !(eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eInSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    MI_ASSERT("ai_api.c", 1778, !(eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u16ChanlNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u16ChanlNum = 2;
            break;
        default:
            u16ChanlNum = 0;
            DBG_ERR(1779, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        u16ChanlNum = 1;
    }
    u32SrcUnit = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
    stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
    stSrcStruct.channel = u16ChanlNum;
    stSrcStruct.mode = _MI_AI_GetSrcConvertMode(eInSampleRate, eOutSampleRate);
    MI_ASSERT("ai_api.c", 1790, stSrcStruct.mode != MI_AI_ERR_ILLEGAL_PARAM);
    u32SrcUnit = 256;
    stSrcStruct.point_number = u32SrcUnit;
    u32SrcBufSize = IaaSrc_GetBufferSize(stSrcStruct.mode);
    if (u32SrcBufSize == 0)
    {
        DBG_ERR(1805, "src buffer size is zero!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Src buffer size:%d.\n", __FUNCTION__, 1808, u32SrcBufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf == NULL)
    {
        DBG_ERR(1813, "Malloc IaaSrc_GetBufferSize failed.\n");
        return MI_AI_ERR_NOMEM;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle = IaaSrc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf, (SRCStructProcess *)&stSrcStruct.WaveIn_srate);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle == NULL)
    {
        DBG_ERR(1822, "_MI_AI_ReSmpInit Fail !!!!!\n");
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

    MI_ASSERT("ai_api.c", 1839, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1839, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 1840, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1840, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    MI_ASSERT("ai_api.c", 1844, !(eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    MI_ASSERT("ai_api.c", 1845, !(eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u16ChanlNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u16ChanlNum = 2;
            break;
        default:
            u16ChanlNum = 0;
            DBG_ERR(1847, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
    }
    u32SrcUnit = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
    stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
    stSrcStruct.channel = u16ChanlNum;
    stSrcStruct.mode = _MI_AI_GetSrcConvertMode(eInSampleRate, eOutSampleRate);
    MI_ASSERT("ai_api.c", 1852, stSrcStruct.mode != MI_AI_ERR_ILLEGAL_PARAM);
    u32SrcUnit = 256;
    stSrcStruct.point_number = u32SrcUnit;
    u32SrcBufSize = IaaSrc_GetBufferSize(stSrcStruct.mode);
    if (u32SrcBufSize == 0)
    {
        DBG_ERR(1862, "Dev%d Chn%d src buffer size is zero!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Dev%d Chn%d Src buffer size:%d.\n", __FUNCTION__, 1865, AiDevId, AiChn, u32SrcBufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn == NULL)
    {
        DBG_ERR(1871, "Dev%d Chn%d Malloc IaaSrc_GetBufferSize failed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn == NULL)
    {
        DBG_ERR(1878, "Dev%d Chn%d Malloc IaaSrc_GetBufferSize failed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn = IaaSrc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn, (SRCStructProcess *)&stSrcStruct.WaveIn_srate);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn == NULL)
    {
        DBG_ERR(1887, "Dev%d Chn%d IaaSrc_Init Fail !!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn = IaaSrc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAoIn, (SRCStructProcess *)&stSrcStruct.WaveIn_srate);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn == NULL)
    {
        DBG_ERR(1896, "Dev%d Chn%d IaaSrc_Init Fail !!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NULL_PTR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_SrcDeinitForVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 1908, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 1908, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 1909, AiChn >= 0);
    MI_ASSERT("ai_api.c", 1909, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn != NULL)
    {
        IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAiIn = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn != NULL)
    {
        CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBufForVqeAiIn = NULL;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn != NULL)
    {
        IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandleForVqeAoIn);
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
    MI_ASSERT("ai_api.c", 1943, pstG726Info != NULL);
    g726_init(pstG726Info, s32BitRate);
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
        MI_ASSERT("ai_api.c", 1960, pstG726Info != NULL);
        memset(pstG726Info, 0, sizeof(stG726State_t));
        switch (stAiAencConfig.stAencG726Cfg.eG726Mode)
        {
            case E_MI_AUDIO_G726_MODE_16:
                _MI_AI_G726Init(AiDevId, pstG726Info, 16000);
                DBG_INFO(1968, "_MI_AI_G726Init 16k\n");
                break;
            case E_MI_AUDIO_G726_MODE_24:
                _MI_AI_G726Init(AiDevId, pstG726Info, 24000);
                DBG_INFO(1972, "_MI_AI_G726Init 24k\n");
                break;
            case E_MI_AUDIO_G726_MODE_32:
                _MI_AI_G726Init(AiDevId, pstG726Info, 32000);
                DBG_INFO(1976, "_MI_AI_G726Init 32k\n");
                break;
            case E_MI_AUDIO_G726_MODE_40:
                _MI_AI_G726Init(AiDevId, pstG726Info, 40000);
                DBG_INFO(1980, "_MI_AI_G726Init 40k\n");
                break;
            default:
                DBG_ERR(1983, "G726 Mode is not find:%d\n", stAiAencConfig.stAencG726Cfg.eG726Mode);
                CamOsMemRelease(pstG726Info);
                return MI_AI_ERR_AENC_ERR;
        }
    }
    goto out;
out:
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

    MI_ASSERT("ai_api.c", 2004, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2004, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2005, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2005, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2006, pstVqeConfig != NULL);
    eSampleRate = pstVqeConfig->s32WorkSampleRate;
    MI_ASSERT("ai_api.c", 2009, !(eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000)
    {
        DBG_ERR(2013, "Dev%d Chn%d Vqe not support 32K!!!\n", AiDevId, AiChn);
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
            DBG_ERR(2020, "eIaaSampleRate is illegal %d\n", eSampleRate);
    }
    stApcBufCfg.agc_enable = 1;
    stApcBufCfg.anr_enable = 1;
    stApcBufCfg.dr_enable = 0;
    stApcBufCfg.eq_enable = 1;
    stApcBufCfg.vad_enable = 0;
    u32BufSize = IaaApc_GetBufferSize((AudioApcBufferConfig *)&stApcBufCfg.anr_enable);
    if (u32BufSize == 0)
    {
        DBG_ERR(2031, "Dev%d Chn%d Apc buf size is zero!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Dev%d Chn%d Vqe buffer size:%d.\n", __FUNCTION__, 2034, AiDevId, AiChn, u32BufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf = CamOsMemAlloc(u32BufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf == NULL)
    {
        DBG_ERR(2039, "Dev%d Chn%d Malloc IaaApc_GetBuffer failed\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle = IaaApc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf, (AudioProcessInit *)&stApstruct.point_number, (AudioApcBufferConfig *)&stApcBufCfg.anr_enable);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL)
    {
        DBG_ERR(2049, "Dev%d Chn%d IaaApc_Init FAIL !!!!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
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

    MI_ASSERT("ai_api.c", 2067, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2067, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2068, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2068, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2069, pstVqeConfig != NULL);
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
                DBG_ERR(2077, "eIaaNrSpeed is illegal %d\n", pstVqeConfig->stAnrCfg.eNrSpeed);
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
                DBG_ERR(2099, "eHpfFreq is illegal = %d \n", pstVqeConfig->stHpfCfg.eHpfFreq);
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
        DBG_ERR(2137, "Dev%d Chn%d hApcHandle is NULL!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    s32Ret = IaaApc_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle, pstAnrInfo, pstEqInfo, pstHpfInfo, 0, 0, pstAgcInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2145, "Dev%d Chn%d IaaApc_config FAIL !!!!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL)
    {
        DBG_ERR(2151, "Dev%d Chn%d hApcHandle is NULL!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_ApcDeinit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 2162, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2162, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2163, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2163, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle != NULL)
    {
        IaaApc_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle);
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
    hAedHandle = MI_AED_Init((AedParams *)&stAedparams.sample_rate, &s32PointLength);
    if (hAedHandle == NULL)
    {
        DBG_ERR(2220, "MI_AED_Init FAIL !!!!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_AED_ERR;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAedHandle = hAedHandle;
    eSensitivity = stAiAedConfig.eSensitivity;
    ret = MI_AED_SetSensitivity(hAedHandle, eSensitivity);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2230, "MI_AED_SetSensitivity FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    s32OperatingPoint = stAiAedConfig.s32OperatingPoint;
    ret = MI_AED_SetOperatingPoint(hAedHandle, s32OperatingPoint);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2238, "MI_AED_SetOperatingPoint FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    s32VadThresholdDb = stAiAedConfig.s32VadThresholdDb;
    ret = MI_AED_SetVadThreshold(hAedHandle, s32VadThresholdDb);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2246, "MI_AED_SetVadThreshold FAIL !!! Invalid handle\n");
        return MI_AI_ERR_AED_ERR;
    }
    s32LsdThresholdDb = stAiAedConfig.s32LsdThresholdDb;
    ret = MI_AED_SetLsdThreshold(hAedHandle, s32LsdThresholdDb);
    if (ret != MI_BCRY_RET_SUCCESS)
    {
        DBG_ERR(2254, "MI_AED_SetLsdThreshold FAIL !!! Invalid handle\n");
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

    MI_ASSERT("ai_api.c", 2270, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2270, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2271, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2271, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2272, pstVqeConfig != NULL);
    eSampleRate = pstVqeConfig->s32WorkSampleRate;
    MI_ASSERT("ai_api.c", 2275, !(eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    if (eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000)
    {
        DBG_ERR(2278, "Dev%d Chn%d Aec only support 8/16K!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2282, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
            DBG_ERR(2287, "eIaaSampleRate is illegal %d\n", eSampleRate);
    }
    u32AecBufSize = IaaAec_GetBufferSize();
    if (u32AecBufSize == 0)
    {
        DBG_ERR(2293, "Dev%d Chn%d Aec buf size is zero!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Dev%d Chn%d Aec buffer size:%d.\n", __FUNCTION__, 2296, AiDevId, AiChn, u32AecBufSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf = CamOsMemAlloc(u32AecBufSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf == NULL)
    {
        DBG_ERR(2301, "Dev%d Chn%d Malloc IaaAec_GetBuffer failed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOMEM;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle = IaaAec_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf, (AudioAecInit *)&stAecInit.point_number);
    return s32Ret;
}

static MI_S32 _MI_AI_AecConfig(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioAecConfig stAecConfig;

    MI_ASSERT("ai_api.c", 2317, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2317, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2318, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2318, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2319, pstVqeConfig != NULL);
    stAecConfig.comfort_noise_enable = pstVqeConfig->stAecCfg.bComfortNoiseEnable;
    stAecConfig.delay_sample = pstVqeConfig->stAecCfg.s16DelaySample;
    memcpy(stAecConfig.suppression_mode_freq, pstVqeConfig->stAecCfg.u32AecSupfreq, 24);
    memcpy(stAecConfig.suppression_mode_intensity, pstVqeConfig->stAecCfg.u32AecSupIntensity, 28);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle == NULL)
    {
        DBG_ERR(2333, "Dev%d Chn%d IaaAec_Init FAIL !!!!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    s32Ret = IaaAec_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle, (AudioAecConfig *)&stAecConfig.comfort_noise_enable);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2340, "Dev%d Chn%d IaaAec_Config FAIL !!!!!!!!!!!!!!!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_VQE_ERR;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_AecDeinit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 2351, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2351, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2352, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2352, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle != NULL)
    {
        IaaAec_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle);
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

    MI_ASSERT("ai_api.c", 2377, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2377, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2378, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2378, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    u32BufferSize = IaaSsl_GetBufferSize();
    if (u32BufferSize == 0)
    {
        DBG_ERR(2390, "Ssl buffer size is zero!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Ssl buffer size is %d.\n", __FUNCTION__, 2393, u32BufferSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf = CamOsMemAlloc(u32BufferSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf == NULL)
    {
        DBG_ERR(2398, "Malloc IaaSsl_GetBufferSize failed\n");
        return MI_AI_ERR_NOMEM;
    }
    memset(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf, 0, u32BufferSize);
    memset(&stAudioSslInit, 0, sizeof(AudioSslInit));
    memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
    stAudioSslInit.point_number = 128;
    stAudioSslInit.sample_rate = eSampleRate;
    stAudioSslInit.mic_distance = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.u32MicDistance;
    stAudioSslInit.bf_mode = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode;
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle = IaaSsl_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf, (AudioSslInit *)&stAudioSslInit.point_number);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle == NULL)
    {
        DBG_ERR(2417, "IaaSsl_Init FAIL !!!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_SSL_ERR;
    }
    stAudioSslConfig.temperature = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32Temperature;
    stAudioSslConfig.noise_gate_dbfs = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32NoiseGateDbfs;
    stAudioSslConfig.direction_frame_num = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr.s32DirectionFrameNum;
    handle = IaaSsl_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, (AudioSslConfig *)&stAudioSslConfig.temperature);
    if (handle == NULL)
    {
        DBG_ERR(2428, "IaaSsl_Config FAIL !!!!!!!!!!!!!!!!\n");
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

    MI_ASSERT("ai_api.c", 2445, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2445, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2446, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2446, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe == 1)
    {
        eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    u32BufferSize = IaaBf_GetBufferSize();
    if (u32BufferSize == 0)
    {
        DBG_ERR(2458, "Bf buffer size is zero!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Bf buffer size is %d.\n", __FUNCTION__, 2461, u32BufferSize);
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf = CamOsMemAlloc(u32BufferSize);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf == NULL)
    {
        DBG_ERR(2466, "Malloc IaaBf_GetBufferSize failed\n");
        return MI_AI_ERR_NOMEM;
    }
    memset(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf, 0, u32BufferSize);
    memset(&stAudioBfInit, 0, sizeof(AudioBfInit));
    memset(&stAudioBfConfig, 0, sizeof(AudioBfConfig));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2474, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
    }
    stAudioBfInit.point_number = 128;
    stAudioBfInit.sample_rate = eSampleRate;
    stAudioBfInit.mic_distance = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfInitAttr.u32MicDistance;
    stAudioBfInit.channel = u32ChnNum;
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle = IaaBf_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf, (AudioBfInit *)&stAudioBfInit.point_number);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle == NULL)
    {
        DBG_ERR(2485, "IaaBf_Init FAIL !!!!!!!!!!!!!!!!!\n");
        return MI_AI_ERR_BF_ERR;
    }
    stAudioBfConfig.noise_estimation = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32NoiseEstimation;
    stAudioBfConfig.noise_gate_dbfs = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32NoiseGateDbfs;
    stAudioBfConfig.noise_supression_mode = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32NoiseSupressionMode;
    stAudioBfConfig.output_gain = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.outputGain;
    stAudioBfConfig.temperature = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr.s32Temperature;
    handle = IaaBf_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle, (AudioBfConfig *)&stAudioBfConfig.temperature);
    if (handle == NULL)
    {
        DBG_ERR(2498, "IaaBf_Config FAIL !!!!!!!!!!!!!!!!\n");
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

    MI_ASSERT("ai_api.c", 2524, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2524, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2525, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2525, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2526, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 2527, pstOutputQueue != NULL);
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8OutputBuff;
    MI_ASSERT("ai_api.c", 2532, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 2533, pu8OutputBuff != NULL);
    MI_ASSERT("ai_api.c", 2534, _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth == E_MI_AUDIO_BIT_WIDTH_16);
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
            DBG_ERR(2535, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
    }
    MI_ASSERT("ai_api.c", 2536, !(_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2537, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
    }
    MI_ASSERT("ai_api.c", 2538, !(pstInputQueue != &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueue && pstInputQueue != &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueueForVqeAiIn && pstInputQueue != &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueueForVqeAoIn));
    if (pstInputQueue == &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueue && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        u32ChnNum = 1;
    }
    if (pstInputQueue == &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueue)
    {
        hSrcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle;
        fpResIn = _gastResInData[AiChn];
        fpResOut = _gastResOutData[AiChn];
    }
    else if (pstInputQueue == &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSrcQueueForVqeAiIn)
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
    MI_ASSERT("ai_api.c", 2567, hSrcHandle != NULL);
    u32SrcUnit = 256;
    s32GetSize = (s32BitwidthByte * u32SrcUnit) * u32ChnNum;
    while (s32GetSize <= pstInputQueue->s32Size)
    {
        memset(pu8InputBuff, 0, 25600);
        memset(pu8OutputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2578, "Dev%d Chn%d Failed to call _MI_AI_QueueDraw!!!\n", AiDevId, AiChn);
            return s32Ret;
        }
        s32SrcOutSample = 0;
        if (fpResIn != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, fpResIn);
        }
        if (hSrcHandle == NULL)
        {
            DBG_ERR(2591, "Dev%d Chn%d hSrcHandle is NULL!!!!.\n", AiDevId, AiChn);
        }
        else
        {
            s32SrcOutSample = IaaSrc_Run(hSrcHandle, (short int *)pu8InputBuff, (short int *)pu8OutputBuff, u32SrcUnit);
        }
        if (((s32SrcOutSample * s32BitwidthByte) * u32ChnNum) > 25600U)
        {
            DBG_ERR(2600, "Dev%d Chn%d Src out size is too big:%d\n", AiDevId, AiChn, s32SrcOutSample * s32BitwidthByte);
            return MI_AI_ERR_NOBUF;
        }
        if (fpResOut != NULL)
        {
            fwrite(pu8OutputBuff, (s32SrcOutSample * s32BitwidthByte) * u32ChnNum, 1, fpResOut);
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, (s32SrcOutSample * s32BitwidthByte) * u32ChnNum);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2612, "Dev%d Chn%d Failed to call _MI_AI_QueueInsert!!!\n", AiDevId, AiChn);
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
    MI_ASSERT("ai_api.c", 2652, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2652, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2653, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2653, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2654, pstAiBufInfo != NULL);
    MI_ASSERT("ai_api.c", 2655, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 2656, pstOutputQueue != NULL);
    eBitWidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    MI_ASSERT("ai_api.c", 2658, eBitWidth == E_MI_AUDIO_BIT_WIDTH_16);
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
            DBG_ERR(2660, "BitWidth is illegal = %u.\n", eBitWidth);
    }
    eSoundMode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    MI_ASSERT("ai_api.c", 2662, !(eSoundMode != E_MI_AUDIO_SOUND_MODE_MONO && eSoundMode != E_MI_AUDIO_SOUND_MODE_STEREO && eSoundMode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    switch (eSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2663, "eSoundmode is illegal = %u.\n", eSoundMode);
    }
    s32GetSize = pstInputQueue->s32Size;
    if (((u32BitwidthByte * u32ChnNum) * 128) > s32GetSize)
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
    MI_ASSERT("ai_api.c", 2681, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 2682, pu8OutputBuff != NULL);
    hAecHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle;
    MI_ASSERT("ai_api.c", 2685, hAecHandle != NULL);
    pstAecRefQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAecRefQueue;
    MI_ASSERT("ai_api.c", 2687, pstAecRefQueue != NULL);
    MI_ASSERT("ai_api.c", 2688, pstAecRefQueue->s32Size == pstInputQueue->s32Size);
    memset(pu8OutputBuff, 0, 25600);
    s32Ret = _MI_AI_QueueDraw(pstAecRefQueue, pu8OutputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2694, "AEC Ref Queue have not enough data!!!!\n");
        return 0;
    }
    memset(pu8InputBuff, 0, 25600);
    s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2702, "AEC Queue have not enough data!!!!\n");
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
        if (u32FileMaxSize == 0 || u32FileSize < (u32FileMaxSize << 10))
        {
            if (filpAecAiInWr != NULL)
            {
                s32WriteSize = fwrite(pu8InputBuff, 1, s32GetSize, filpAecAiInWr);
                if (s32WriteSize < 0)
                {
                    DBG_WRN(2728, "AecAiInWr write failed\n");
                }
            }
            else DBG_WRN(2733, "Dev%dCh%d s32FdAecAiInWr is error.\n", AiDevId, AiChn);
            if (filpAecAoInWr != NULL)
            {
                s32WriteSize = fwrite(pu8OutputBuff, 1, s32GetSize, filpAecAoInWr);
                if (s32WriteSize < 0)
                {
                    DBG_WRN(2741, "FdAecAoInWr write failed\n");
                }
            }
            else DBG_WRN(2746, "Dev%dCh%d s32FdAecAoInWr is error.\n", AiDevId, AiChn);
        }
    }
    u32AECSampleUnitByte = (u32BitwidthByte * u32ChnNum) * 128;
    u32AECOutBytes = s32GetSize;
    u32AECWrPtr = 0;
    if ((u32AECOutBytes % u32AECSampleUnitByte) != 0)
    {
        DBG_WRN(2756, "u32AECOutBytes[%d] size is not aligned!!!!!\n", u32AECOutBytes);
    }
    while (u32AECOutBytes >= u32AECSampleUnitByte)
    {
        if (u32AECWrPtr >= 25600)
        {
            DBG_WRN(2763, "AEC write pointer is out of buffer.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        if (hAecHandle == NULL)
        {
            DBG_ERR(2769, "hAecHandle is NULL!!!!!!.\n");
        }
        else
        {
            IaaAec_Run(hAecHandle, (MI_U16 *)(&pu8InputBuff[u32AECWrPtr]), (MI_U16 *)(&pu8OutputBuff[u32AECWrPtr]));
        }
        u32AECOutBytes -= u32AECSampleUnitByte;
        u32AECWrPtr += u32AECSampleUnitByte;
    }
    if (u32AECWrPtr != s32GetSize)
    {
        DBG_WRN(2781, "u32AECWrPtr[%d] != s32GetSize[%d].\n", u32AECWrPtr, s32GetSize);
    }
    if (_gastAecOutData[AiChn] != NULL)
    {
        fwrite(pu8InputBuff, s32GetSize, 1, _gastAecOutData[AiChn]);
    }
    s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2792, "Failed to call _MI_AI_QueueInsert!!!\n");
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_New_DoAEC(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t stAiBufInfo, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 2809, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2809, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2810, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2810, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2811, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 2812, pstOutputQueue != NULL);
    s32Ret = _MI_AI_DoAecAlgorithm(AiDevId, AiChn, &stAiBufInfo, pstInputQueue, pstOutputQueue);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2817, "Dev%d Chn%d failed to call _MI_AI_DoAecAlgorithm!!!\n", AiDevId, AiChn);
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

    MI_ASSERT("ai_api.c", 2839, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2839, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2841, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2841, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2843, pstInputQueue != NULL);
    eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    MI_ASSERT("ai_api.c", 2846, !(eSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
    eBitWidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    MI_ASSERT("ai_api.c", 2849, eBitWidth == E_MI_AUDIO_BIT_WIDTH_16);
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
            DBG_ERR(2850, "BitWidth is illegal = %u.\n", eBitWidth);
    }
    eSoundMode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    MI_ASSERT("ai_api.c", 2853, !(eSoundMode != E_MI_AUDIO_SOUND_MODE_MONO && eSoundMode != E_MI_AUDIO_SOUND_MODE_STEREO && eSoundMode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    switch (eSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(2854, "eSoundmode is illegal = %u.\n", eSoundMode);
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 2856, pu8InputBuff != NULL);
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
    hAedHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAedHandle;
    if (hAedHandle == NULL)
    {
        DBG_ERR(2878, "Aed handle is NULL !!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    while (u32GetSize <= pstInputQueue->s32Size)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2888, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastAedData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize, 1, _gastAedData[AiChn]);
        }
        MI_AED_Run(hAedHandle, (short int *)pu8InputBuff);
        bAcousticEventDetected = (MI_BOOL)MI_AED_GetResult(hAedHandle) != 0 || bAcousticEventDetected != 0;
        MI_AED_RunLsd(hAedHandle, (short int *)pu8InputBuff, 0);
        bLoudSoundDetected = (MI_BOOL)MI_AED_GetLsdResult(hAedHandle) != 0 || bLoudSoundDetected != 0;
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

    MI_ASSERT("ai_api.c", 2931, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 2931, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 2932, AiChn >= 0);
    MI_ASSERT("ai_api.c", 2932, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 2933, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 2934, pstOutputQueue != NULL);
    MI_ASSERT("ai_api.c", 2935, _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth == E_MI_AUDIO_BIT_WIDTH_16);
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
            DBG_ERR(2936, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
    }
    MI_ASSERT("ai_api.c", 2937, !(_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO && _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE));
    u32ChnNum = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.u32ChnNum;
    s32GetSize = (s32BitwidthByte * u32ChnNum) * 128;
    if (s32GetSize > pstInputQueue->s32Size)
    {
        return 0;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 2947, pu8InputBuff != NULL);
    hApcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle;
    MI_ASSERT("ai_api.c", 2949, hApcHandle != NULL);
    while (s32GetSize <= pstInputQueue->s32Size)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2957, "Failed to call _MI_AI_QueueDraw!!!\n");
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
            if (u32FileMaxSize == 0 || u32FileSize < (u32FileMaxSize << 10))
            {
                if (filpVqeInWr != NULL)
                {
                    s32WriteSize = fwrite(pu8InputBuff, 1, s32GetSize, filpVqeInWr);
                    if (s32WriteSize < 0)
                    {
                        DBG_WRN(2978, "VqeInWr write failed\n");
                    }
                }
                else DBG_WRN(2983, "Dev%dCh%d s32FdVqeInWr is error.\n", AiDevId, AiChn);
            }
        }
        if (hApcHandle == NULL)
        {
            DBG_ERR(2990, "hApcHandle is NULL!!!!!.\n");
        }
        else
        {
            s32Ret = IaaApc_Run(hApcHandle, (short int *)pu8InputBuff);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(2997, "IaaApc_Run failed\n");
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
            DBG_ERR(3010, "Failed to call _MI_AI_QueueInsert!!!\n");
            return s32Ret;
        }
        if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1)
        {
            if (u32FileMaxSize == 0 || u32FileSize < (u32FileMaxSize << 10))
            {
                if (filpVqeOutWr != NULL)
                {
                    s32WriteSize = fwrite(pu8InputBuff, 1, s32GetSize, filpVqeOutWr);
                    if (s32WriteSize < 0)
                    {
                        DBG_WRN(3023, "VqeOutWr write failed\n");
                    }
                }
                else DBG_WRN(3028, "Dev%dCh%d s32FdVqeOutWr is error.\n", AiDevId, AiChn);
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

    MI_ASSERT("ai_api.c", 3053, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3053, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3054, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3054, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3055, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3056, pstOutputQueue != NULL);
    if (eG711Type != E_MI_AUDIO_AENC_TYPE_G711A && eG711Type != E_MI_AUDIO_AENC_TYPE_G711U)
    {
        DBG_ERR(3059, "Invalid G711 type!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        for (u32ChnIndex = 0; u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIndex++)
        {
            if (pstInputQueue == &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue)
            {
                break;
            }
        }
        if (u32ChnIndex == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
        {
            DBG_WRN(3075, "Can't find Aenc Channel.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO || _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        u32ChnIndex = AiChn;
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8InputBuff;
    pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8OutputBuff;
    MI_ASSERT("ai_api.c", 3087, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 3088, pu8OutputBuff != NULL);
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
            DBG_ERR(3103, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastEncInData[u32ChnIndex] != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastEncInData[u32ChnIndex]);
        }
        switch (eG711Type)
        {
            case E_MI_AUDIO_AENC_TYPE_G711A:
                G711Encoder((short int *)pu8InputBuff, pu8OutputBuff, s32GetSize >> 1, 0);
                break;
            case E_MI_AUDIO_AENC_TYPE_G711U:
                G711Encoder((short int *)pu8InputBuff, pu8OutputBuff, s32GetSize >> 1, 1);
                break;
            default:
                DBG_WRN(3123, "G711 Enocder Type not find:%d\n", eG711Type);
                return MI_AI_ERR_NOT_PERM;
        }
        if (_gastEncOutData[u32ChnIndex] != NULL)
        {
            fwrite(pu8OutputBuff, s32GetSize >> 1, 1, _gastEncOutData[u32ChnIndex]);
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, s32GetSize >> 1);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3135, "Failed to call _MI_AI_QueueInsert!!!\n");
            return s32Ret;
        }
    }
    else
    {
        DBG_ERR(3141, "Input queue size[%d] is out of range.\n", pstInputQueue->s32Size);
        return MI_AI_ERR_AENC_ERR;
    }
    return s32Ret;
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

    MI_ASSERT("ai_api.c", 3168, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3168, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3169, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3169, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3170, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3171, pstOutputQueue != NULL);
    if (eG726Mode != E_MI_AUDIO_G726_MODE_16 && eG726Mode != E_MI_AUDIO_G726_MODE_24 && eG726Mode != E_MI_AUDIO_G726_MODE_32 && eG726Mode != E_MI_AUDIO_G726_MODE_40)
    {
        DBG_ERR(3179, "Invalid G726 Type!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        for (u32ChnIndex = 0; u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIndex++)
        {
            if (pstInputQueue == &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue)
            {
                break;
            }
        }
        if (u32ChnIndex == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
        {
            DBG_WRN(3195, "Can't find Aenc Channel.\n");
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
    MI_ASSERT("ai_api.c", 3215, pu8InputBuff != NULL);
    MI_ASSERT("ai_api.c", 3216, pu8OutputBuff != NULL);
    memset(pu8InputBuff, 0, 25600);
    memset(pu8OutputBuff, 0, 25600);
    s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3223, "Failed to call _MI_AI_QueueDraw!!!\n");
        return s32Ret;
    }
    hG726Handle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].hG726Handle;
    MI_ASSERT("ai_api.c", 3228, hG726Handle != NULL);
    if (_gastEncInData[u32ChnIndex] != NULL)
    {
        fwrite(pu8InputBuff, s32GetSize, 1, _gastEncInData[u32ChnIndex]);
    }
    if (hG726Handle == NULL)
    {
        DBG_ERR(3236, "hG726Handle is NULL!!!!!.\n");
    }
    else
    {
        s32WriteSize = g726_encode(hG726Handle, pu8OutputBuff, (const short int *)pu8InputBuff, s32GetSize >> 1);
    }
    if (s32WriteSize <= 0)
    {
        DBG_WRN(3245, "s32WriteSize:%d\n", s32WriteSize);
        return MI_AI_ERR_AENC_ERR;
    }
    if (_gastEncOutData[u32ChnIndex] != NULL)
    {
        fwrite(pu8OutputBuff, s32WriteSize, 1, _gastEncOutData[u32ChnIndex]);
    }
    s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, s32WriteSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3257, "Failed to call _MI_AI_QueueInsert!!!\n");
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_DoAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AI_AencConfig_t *pstAiAencInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 3274, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3274, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3275, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3275, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3276, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3277, pstOutputQueue != NULL);
    MI_ASSERT("ai_api.c", 3278, pstAiAencInfo != NULL);
    switch (pstAiAencInfo->eAencType)
    {
        case E_MI_AUDIO_AENC_TYPE_G711A:
        case E_MI_AUDIO_AENC_TYPE_G711U:
            s32Ret = _MI_AI_G711Encoder(AiDevId, AiChn, pstInputQueue, pstOutputQueue, pstAiAencInfo->eAencType);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3288, "Failed to call _MI_AI_G711Encoder!!!\n");
                return s32Ret;
            }
            break;
        case E_MI_AUDIO_AENC_TYPE_G726:
            s32Ret = _MI_AI_G726Encoder(AiDevId, AiChn, pstInputQueue, pstOutputQueue, pstAiAencInfo->stAencG726Cfg.eG726Mode);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3297, "Failed to call _MI_AI_G726Encoder!!!\n");
                return s32Ret;
            }
            break;
        default:
            DBG_ERR(3303, "AencType is not find:%d\n", pstAiAencInfo->eAencType);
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

    MI_ASSERT("ai_api.c", 3325, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3325, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3326, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3326, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3327, pstInputQueue != NULL);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(3331, "SSL only support stereo mode!!!\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslInitAttr.bBfMode != 0)
    {
        DBG_ERR(3337, "SSL bBfMode must be FALSE when disable Bf!!!\n");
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
            DBG_ERR(3349, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(3350, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 3353, pu8InputBuff != NULL);
    u32GetSize = (u32BitwidthByte * u32ChnNum) * 128;
    hSslHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle;
    if (hSslHandle == NULL)
    {
        DBG_ERR(3359, "SSL handle is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    while (u32GetSize <= pstInputQueue->s32Size)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3369, "Failed to call _MI_AI_QueueDraw!!!\n");
            return s32Ret;
        }
        if (_gastSslData[AiChn] != NULL)
        {
            fwrite(pu8InputBuff, u32GetSize, 1, _gastSslData[AiChn]);
        }
        s32Err = IaaSsl_Run(hSslHandle, (short int *)pu8InputBuff);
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
            DBG_ERR(3385, "Dev%d Chn%d failed to call IaaSsl_Run!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_SSL_ERR;
        }
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32SslFrameIndex = 0;
        s32doa = IaaSsl_Get_Direction(hSslHandle);
        if (s32doa != -32767)
        {
            if (s32doa != -112)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32SslDoa = s32doa;
            }
        }
        else
        {
            DBG_ERR(3404, "IaaSsl_Get_Direction FAIL !!!!!!!!!!\n");
            return MI_AI_ERR_SSL_ERR;
        }
        hSslHandle = IaaSsl_Reset(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf, (AudioSslInit *)&stAudioSslInit.point_number);
        if (hSslHandle == NULL)
        {
            DBG_ERR(3411, "IaaSsl_Reset FAIL !!!!!!!!!!\n");
            return MI_AI_ERR_SSL_ERR;
        }
        hSslHandle = IaaSsl_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, (AudioSslConfig *)&stAudioSslConfig.temperature);
        if (hSslHandle == NULL)
        {
            DBG_ERR(3418, "IaaSsl_Config FAIL !!!!!!!!!!\n");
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

    MI_ASSERT("ai_api.c", 3443, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3443, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3444, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3444, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3445, pstInputQueue != NULL);
    MI_ASSERT("ai_api.c", 3446, pstOutputQueue != NULL);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(3450, "SSL and BF only support stereo mode!!!\n");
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
            DBG_ERR(3468, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
    }
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnNum = 2;
            break;
        default:
            u32ChnNum = 0;
            DBG_ERR(3469, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
    }
    pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8InputBuff;
    MI_ASSERT("ai_api.c", 3471, pu8InputBuff != NULL);
    u32GetSize = (u32BitwidthByte * u32ChnNum) * 128;
    if (u32BfDoaMode == 1)
    {
        hSslHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle;
        if (hSslHandle == NULL)
        {
            DBG_ERR(3480, "SSL handle is NULL!!!\n");
            return MI_AI_ERR_NULL_PTR;
        }
    }
    hBfHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle;
    if (hBfHandle == NULL)
    {
        DBG_ERR(3488, "BF handle is NULL!!!\n");
        return MI_AI_ERR_NULL_PTR;
    }
    while (u32GetSize <= pstInputQueue->s32Size)
    {
        memset(pu8InputBuff, 0, 25600);
        s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3498, "Failed to call _MI_AI_QueueDraw!!!\n");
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
            s32doa = IaaSsl_Run(hSslHandle, (short int *)pu8InputBuff);
            if (s32doa == -32767)
            {
                DBG_ERR(3524, "Dev%d Chn%d failed to IaaSsl_Run!!!\n", AiDevId, AiChn);
                return MI_AI_ERR_SSL_ERR;
            }
        }
        else
        {
            s32doa = 0;
        }
        s32Ret = IaaBf_Run(hBfHandle, (short int *)pu8InputBuff, &s32doa);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3536, "IaaBf_Run FAIL !!!!!!!!!!!!!!!\n");
            return MI_AI_ERR_BF_ERR;
        }
        s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, u32GetSize >> 1);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3543, "Failed to call _MI_AI_QueueInsert!!!\n");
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

    MI_ASSERT("ai_api.c", 3568, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3568, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3569, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3569, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3570, pstChnQueue != NULL);
    MI_ASSERT("ai_api.c", 3571, pstFrm != NULL);
    MI_ASSERT("ai_api.c", 3573, pu8ChnBuff != NULL);
    if (pstChnQueue->s32Size >= 0 && pstChnQueue->s32Size <= 25600)
    {
        memset(pu8ChnBuff, 0, 25600);
        s32GetSize = pstChnQueue->s32Size;
        s32Ret = _MI_AI_QueueDraw(pstChnQueue, pu8ChnBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(3582, "_MI_AI_QueueDraw failed\n");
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
    DBG_ERR(3597, "Chn queue size[%d] is out of range.\n", pstChnQueue->s32Size);
    return MI_AI_ERR_BUF_FULL;
}

static MI_S32 _MI_AI_SendToChnOutputPortForQueueMode(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8ChnBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8ChnBuff;
    MI_S32 s32GetSize = 0;

    MI_ASSERT("ai_api.c", 3616, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 3616, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 3617, AiChn >= 0);
    MI_ASSERT("ai_api.c", 3617, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 3618, pstChnQueue != NULL);
    MI_ASSERT("ai_api.c", 3619, pstFrm != NULL);
    if (pstChnQueue->s32Size >= 0 && pstChnQueue->s32Size <= 25600)
    {
        memset(pu8ChnBuff, 0, 25600);
        s32GetSize = pstChnQueue->s32Size;
        s32Ret = _MI_AI_QueueDraw(pstChnQueue, pu8ChnBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(3629, "_MI_AI_QueueDraw failed\n");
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
            for (u32ChnIdx = 0; u32ChnIdx <= 7; u32ChnIdx++)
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
    MI_ASSERT("ai_api.c", 5238, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5238, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 5241, pstAttr != NULL);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    if (pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_ERR(5253, "Invalid sample rate!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->eBitwidth != E_MI_AUDIO_BIT_WIDTH_16)
    {
        DBG_ERR(5261, "Invalid bit width!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO && pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO && pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE)
    {
        DBG_ERR(5271, "Invalid sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->u32PtNumPerFrm == 0 || pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate)
    {
        DBG_ERR(5279, "Invalid PtNum!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (AiDevId == 2 || AiDevId == 4 || AiDevId == 4 || AiDevId == 5)
    {
        if (pstAttr->eWorkmode == E_MI_AUDIO_MODE_I2S_MASTER) goto out;
        if (pstAttr->eWorkmode == E_MI_AUDIO_MODE_I2S_SLAVE) goto out;
        if (pstAttr->eWorkmode == E_MI_AUDIO_MODE_TDM_MASTER) goto out;
        if (pstAttr->eWorkmode == E_MI_AUDIO_MODE_TDM_SLAVE) goto out;
        DBG_ERR(5296, "Invalid I2S Mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else
    {
out:
        if (_gastAiDevInfoUsr[AiDevId].bDevEnable == 1)
        {
            DBG_ERR(5305, "Dev%d is already enable!!!\n", AiDevId);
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
            else if (_MI_PRINT_GetDebugLevel("ai") != 0)
            {
                printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5321);
                printf("Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
                printf("\033[0m");
                goto out2;
            }
        }
    }
out2:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetPubAttr_t stGetPubAttr;

    _MI_AI_InitLock();
    MI_ASSERT("ai_api.c", 5338, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5338, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 5341, pstAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    memset(&stGetPubAttr, 0, sizeof(MI_AI_GetPubAttr_t));
    stGetPubAttr.AiDevId = AiDevId;
    s32Ret = MI_SYSCALL(MI_AI_GET_PUB_ATTR, &stGetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetPubAttr.stAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else DBG_ERR(5355, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bHasDevEnable;
    MI_U32 u32ChnIdx;

    MI_ASSERT("ai_api.c", 5371, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5371, _MI_AI_GetDevNumOfChip() > AiDevId);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    bHasDevEnable = MI_AI_USER_CHECK_DEV_ENABLE();
    if (bHasDevEnable != 0)
    {
        s32Ret = MI_AI_ERR_BUSY;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevAttrSet != 1)
    {
        DBG_ERR(5385, "Dev%d has not be set pub attribute.\n", AiDevId);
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
            _gastAiDevInfoUsr[AiDevId].bDevEnable = 1;
            for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
            }
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5410);
            printf("Dev%d failed to enable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_ASSERT("ai_api.c", 5437, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5437, _MI_AI_GetDevNumOfChip() > AiDevId);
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
                DBG_ERR(5453, "Dev%d Chn%d is enable.\n", AiDevId, u32ChnIdx);
                s32Ret = MI_AI_ERR_BUSY;
                goto out;
            }
        }
        s32Ret = MI_SYSCALL(MI_AI_DISABLE, &AiDevId);
        if (s32Ret == MI_SUCCESS)
        {
            for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bMute = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
            }
            _gastAiDevInfoUsr[AiDevId].bDevEnable = 0;
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5472);
            printf("Dev%d failed to disable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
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

    MI_ASSERT("ai_api.c", 5500, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5500, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 5503, AiChn >= 0);
    MI_ASSERT("ai_api.c", 5503, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u16ChanlNum = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u16ChanlNum = 2;
            break;
        default:
            u16ChanlNum = 0;
            DBG_ERR(5511, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
            DBG_ERR(5512, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
    }
    u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE && AiChn != 0)
    {
        DBG_ERR(5520, "Queue mode only support channel 0!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(5527, "Dev%d has not been enabled.\n", AiDevId);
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
                DBG_ERR(5617, "Enable channel fail!!!\n");
            }
            else
            {
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_SRC, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_CHN, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd == -1)
                {
                    stChnPort.eModId = E_MI_MODULE_ID_AI;
                    stChnPort.u32DevId = AiDevId;
                    stChnPort.u32ChnId = AiChn;
                    stChnPort.u32PortId = 0;
                    s32Ret = MI_SYS_GetFd(&stChnPort, &s32Fd);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(5637, "Dev%d Chn%d failed to MI_SYS_GetFd!!!\n", AiDevId, AiChn);
                    }
                    MI_ASSERT("ai_api.c", 5639, s32Fd != -1);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = s32Fd;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = 1;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnId = AiChn;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = 1;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = 0;
            }
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5652);
            printf("Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableChn, 0, sizeof(MI_AI_DisableChn_t));
        stDisableChn.AiDevId = AiDevId;
        stDisableChn.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_CHN, &stDisableChn);
        if (s32Err != 0)
        {
            DBG_ERR(5664, "Dev%d Chn%d failed to disable channel in impl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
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

    MI_ASSERT("ai_api.c", 5707, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5707, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 5710, AiChn >= 0);
    MI_ASSERT("ai_api.c", 5710, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(5718, "Dev%d has not been enabled.\n", AiDevId);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5813);
            printf("Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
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

    MI_ASSERT("ai_api.c", 5889, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 5889, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 5892, AiChn >= 0);
    MI_ASSERT("ai_api.c", 5892, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 5895, pstFrm != NULL);
    if (s32MilliSec < 0 && s32MilliSec != -1)
    {
        DBG_ERR(5900, "Invalid paramter s32MilliSec!!!\n");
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
        DBG_ERR(5924, "Dev%d Chn%d Fd:%d is error!!!\n", AiDevId, AiChn, _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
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
            if (u32BufIndex != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq)
            {
                DBG_WRN(6049, "Dev%d Chn%d Buffer(s) is lost due to slow fetching!!!\n", AiDevId, AiChn);
                DBG_WRN(6050, "Current buf index[%d], recording buf index[%d].\n", u32BufIndex, _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq);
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
                for (u32ChnIndex = 1; u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIndex++)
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
                        DBG_WRN(6229, "_MI_AI_QueueInsert failed\n");
                        DBG_WRN(6230, "Aed Queue has not enough size!!!current size[%d] max size[%d].\n", pstAedQueue->s32Size, pstAedQueue->s32Max);
                    }
                }
                if (bSslEnable != 0 && (bBfEnable == 0 || (bBfEnable == 1 && bSetBfDoa == 1)))
                {
                    s32Ret = _MI_AI_QueueInsert(pstSslQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6242, "_MI_AI_QueueInsert failed\n");
                        DBG_WRN(6243, "Aed Queue has not enough size!!!current size[%d] max size[%d].\n", pstSslQueue->s32Size, pstSslQueue->s32Max);
                    }
                }
                if (bResampleForVqe != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstSrcQueueForVqeAiIn, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6253, "_MI_AI_QueueInsert failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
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
                            DBG_WRN(6278, "_MI_AI_QueueInsert failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                    }
                }
                else if (bAecEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstAecQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6289, "_MI_AI_QueueInsert failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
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
                            DBG_WRN(6315, "_MI_AI_QueueInsert failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                    }
                }
                else if (bBfEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstBfQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6326, "_MI_AI_QueueInsert failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bApcEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstApcQuque, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6336, "_MI_AI_QueueInsert failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstSrcQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6346, "_MI_AI_QueueInsert failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bAencEnable != 0)
                {
                    s32Ret = _MI_AI_QueueInsert(pstAencQueue, pu8ChnData, u32CopySize);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6356, "_MI_AI_QueueInsert failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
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
                        DBG_WRN(6373, "_MI_AI_DoAed failed\n");
                    }
                }
                if (bSslEnable != 0 && (bBfEnable == 0 || (bBfEnable == 1 && bSetBfDoa == 1)))
                {
                    s32Ret = _MI_AI_DoSsl(AiDevId, u32ChnIndex, pstSslQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6384, "_MI_AI_DoSsl failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                if (bResampleForVqe != 0 && bAecEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstAecQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6396, "_MI_AI_DoSrc failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                    if (AiDevId != 2)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstAecRefQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6406, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                    }
                }
                else
                {
                    if (bResampleForVqe != 0 && bBfEnable != 0)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstBfQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6417, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        if (AiDevId == 2) goto out2;
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6427, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                    if (bResampleForVqe != 0 && bApcEnable != 0)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstApcQuque);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6439, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        if (AiDevId == 2) goto out2;
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6449, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                    if (bResampleForVqe != 0 && bResampleEnbale != 0)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstSrcQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6461, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        if (AiDevId == 2) goto out2;
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6471, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                    if (bResampleForVqe != 0 && bAencEnable != 0)
                    {
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstAencQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6483, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        if (AiDevId == 2) goto out2;
                        s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_WRN(6493, "_MI_AI_DoSrc failed\n");
                            MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                            goto out4;
                        }
                        _MI_AI_QueueClear(pstGarbageQueue);
                        goto out2;
                    }
                    if (bResampleForVqe == 0) goto out2;
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAiIn, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6505, "_MI_AI_DoSrc failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                    if (AiDevId == 2) goto out2;
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueueForVqeAoIn, pstGarbageQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6515, "_MI_AI_DoSrc failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                    _MI_AI_QueueClear(pstGarbageQueue);
                    goto out2;
                }
out2:
                if (bAecEnable != 0 && bBfEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstBfQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6529, "_MI_AI_DoAEC failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bAecEnable != 0 && bApcEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstApcQuque);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6539, "_MI_AI_DoAEC failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bAecEnable != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6549, "_MI_AI_DoAEC failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bAecEnable != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6559, "_MI_AI_DoAEC failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bAecEnable != 0)
                {
                    s32Ret = _MI_AI_New_DoAEC(AiDevId, u32ChnIndex, stAiBufInfo, pstAecQueue, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6569, "_MI_AI_DoAEC failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                if (bBfEnable != 0 && bApcEnable != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstApcQuque);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6581, "_MI_AI_DoSslAndBf failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bBfEnable != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6591, "_MI_AI_DoSslAndBf failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bBfEnable != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6601, "_MI_AI_DoSslAndBf failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bBfEnable != 0)
                {
                    s32Ret = _MI_AI_DoBf(AiDevId, u32ChnIndex, pstBfQueue, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6611, "_MI_AI_DoSslAndBf failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                if (bApcEnable != 0 && bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoVqe(AiDevId, u32ChnIndex, pstApcQuque, pstSrcQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6623, "_MI_AI_DoVqe failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bApcEnable != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoVqe(AiDevId, u32ChnIndex, pstApcQuque, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6633, "_MI_AI_DoVqe failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bApcEnable != 0)
                {
                    s32Ret = _MI_AI_DoVqe(AiDevId, u32ChnIndex, pstApcQuque, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6643, "_MI_AI_DoVqe failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                if (bResampleEnbale != 0 && bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueue, pstAencQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6655, "_MI_AI_DoSrc failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                else if (bResampleEnbale != 0)
                {
                    s32Ret = _MI_AI_DoSrc(AiDevId, u32ChnIndex, pstSrcQueue, pstChnQueue);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6665, "_MI_AI_DoSrc failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                        goto out4;
                    }
                }
                if (bAencEnable != 0)
                {
                    s32Ret = _MI_AI_DoAenc(AiDevId, u32ChnIndex, pstAencQueue, pstChnQueue, pstAiAencInfo);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_WRN(6677, "_MI_AI_DoAenc failed\n");
                        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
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
                    if (s32Ret == MI_SUCCESS)
                    {
                        continue;
                    }
                    DBG_WRN(6702, "_MI_AI_SendToChnOutputPort failed\n");
                    MI_SYS_ChnOutputPortPutBuf(hAiHandle);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
                    goto out4;
                }
                if (_gastChnData[u32ChnIndex] != NULL)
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
            else
            {
out3:;
            }
        }
    }
out4:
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

    MI_ASSERT("ai_api.c", 6766, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6766, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 6767, AiChn >= 0);
    MI_ASSERT("ai_api.c", 6767, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 6768, pstFrm != NULL);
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
        DBG_ERR(6783, "Dev%d Chn%d has no frame to release.\n", AiDevId, AiChn);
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
            goto out;
        }
    }
out:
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

    MI_ASSERT("ai_api.c", 6829, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6829, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 6830, AiChn >= 0);
    MI_ASSERT("ai_api.c", 6830, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 6831, pstChnParam != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(6855, "Device is not enable!!!\n");
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
        if (bEnableGainSetting == 1)
        {
            if (pstChnParam->stChnGain.s16RearGain < -60 || pstChnParam->stChnGain.s16RearGain > 30)
            {
                DBG_ERR(6866, "Rear Gain only support -60 ~ 30 dB!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                goto out2;
            }
            if (AiDevId == 0 || AiDevId == 4)
            {
                if (pstChnParam->stChnGain.s16FrontGain < 0 || pstChnParam->stChnGain.s16FrontGain > 21)
                {
                    DBG_ERR(6877, "Amic Front Gain only support 0~21!!!\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    goto out2;
                }
            }
            else
            {
                if (AiDevId == 3)
                {
                    if (pstChnParam->stChnGain.s16FrontGain >= 0)
                    {
                        if (pstChnParam->stChnGain.s16FrontGain <= 7) goto out;
                    }
                    DBG_ERR(6887, "Linein Front Gain only support 0~7!!!\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    goto out2;
                }
                if (AiDevId != 2)
                {
                    if (AiDevId != 4) goto out;
                }
                DBG_ERR(6894, "Device I2S Rx does not support gain setting!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                goto out2;
            }
        }
out:
        if (bEnableGainSetting == 0)
        {
            DBG_ERR(6902, "No parameters need to be set!!!\n");
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        }
        else
        {
            memset(&stSetChnParam, 0, sizeof(MI_AI_SetChnParam_t));
            stSetChnParam.AiDevId = AiDevId;
            stSetChnParam.AiChn = AiChn;
            memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AI_ChnParam_t));
            s32Ret = MI_SYSCALL(MI_AI_SET_CHN_PARAM, &stSetChnParam);
            if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ai") != 0)
            {
                printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 6914);
                printf("Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
                printf("\033[0m");
                goto out2;
            }
        }
    }
out2:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnParam_t stGetChnParam;

    MI_ASSERT("ai_api.c", 6929, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6929, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 6930, AiChn >= 0);
    MI_ASSERT("ai_api.c", 6930, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 6931, pstChnParam != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(6938, "Device is not enable!!!\n");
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 6953);
            printf("Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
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

    MI_ASSERT("ai_api.c", 6981, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 6981, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 6982, AiChn >= 0);
    MI_ASSERT("ai_api.c", 6982, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 6983, !(eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000));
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
        DBG_ERR(7002, "Don't need to resample!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(7009, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(7016, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable == 1)
    {
        DBG_ERR(7023, "Dev%d Chn%d has been enable resample!!!\n", AiDevId, AiChn);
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
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
            case E_MI_AUDIO_SOUND_MODE_MONO:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(7034, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
                DBG_ERR(7035, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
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
                    DBG_ERR(7067, "Dev%d Chn%d failed to call _MI_AI_ReSmpInit!!!\n", AiDevId, u32ChnIdx);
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
                        IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 7101);
            printf("Dev%d Chn%d failed to enable resample!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableResmp, 0, sizeof(MI_AI_DisableReSmp_t));
        stDisableResmp.AiDevId = AiDevId;
        stDisableResmp.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_RE_SMP, &stDisableResmp);
        if (s32Err != 0)
        {
            DBG_ERR(7117, "Dev%d Chn%d failed to disable resample!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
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

    MI_ASSERT("ai_api.c", 7140, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 7140, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 7141, AiChn >= 0);
    MI_ASSERT("ai_api.c", 7141, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(7149, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(7156, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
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
                    IaaSrc_Release(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle);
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
            goto out;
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

    MI_ASSERT("ai_api.c", 7258, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 7258, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 7259, AiChn >= 0);
    MI_ASSERT("ai_api.c", 7259, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 7260, pstVqeConfig != NULL);
    MI_ASSERT("ai_api.c", 7261, !(pstVqeConfig->s32WorkSampleRate != 8000 && pstVqeConfig->s32WorkSampleRate != 16000 && pstVqeConfig->s32WorkSampleRate != 32000 && pstVqeConfig->s32WorkSampleRate != 48000));
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(7311, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(7318, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
            case E_MI_AUDIO_SOUND_MODE_MONO:
                u32ChnNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u32ChnNum = 2;
                break;
            default:
                u32ChnNum = 0;
                DBG_ERR(7324, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
        }
        if (pstVqeConfig->u32ChnNum == 0 || u32ChnNum < pstVqeConfig->u32ChnNum)
        {
            DBG_ERR(7327, "Dev%d Chn%d illegal channel number[%d], sound mode channel number[%d]!!!\n", AiDevId, AiDevId, pstVqeConfig->u32ChnNum, u32ChnNum);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        }
        else if (pstVqeConfig->s32WorkSampleRate == 32000)
        {
            DBG_ERR(7335, "Dev%d Chn%d Vqe does not support 32K!!!\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        }
        else if (pstVqeConfig->bAecOpen == 1)
        {
            if (AiDevId == 2)
            {
                DBG_ERR(7345, "Dev%d Chn%d I2S RX dose not support AEC!!!\n", AiDevId, AiChn);
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
            else
            {
                if (pstVqeConfig->s32WorkSampleRate == 8000) goto out;
                if (pstVqeConfig->s32WorkSampleRate == 16000) goto out;
                DBG_ERR(7353, "Dev%d Chn%d Aec only supports 8/16K.\n", AiDevId, AiChn);
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            }
        }
        else
        {
out:
            if (pstVqeConfig->bHpfOpen == 1)
            {
                if (pstVqeConfig->stHpfCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stHpfCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER)
                {
                    DBG_ERR(7367, "Dev%d Chn%d Hpf dose not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stHpfCfg.eMode);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
                else if (pstVqeConfig->stHpfCfg.eHpfFreq != E_MI_AUDIO_HPF_FREQ_80 && pstVqeConfig->stHpfCfg.eHpfFreq != E_MI_AUDIO_HPF_FREQ_120 && pstVqeConfig->stHpfCfg.eHpfFreq != E_MI_AUDIO_HPF_FREQ_150)
                {
                    DBG_ERR(7376, "Dev%d Chn%d Hpf frequency only supports 80/120/150Hz, current HpfFreq is [%d]Hz.\n", AiDevId, AiChn, pstVqeConfig->stHpfCfg.eHpfFreq);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
                else
                {
                    if (pstVqeConfig->s32WorkSampleRate == 8000) goto out2;
                    if (pstVqeConfig->s32WorkSampleRate == 16000) goto out2;
                    DBG_ERR(7385, "Dev%d Chn%d Hpf only supports 8/16K!!!\n", AiDevId, AiChn);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
            else
            {
out2:
                if (pstVqeConfig->bAnrOpen == 1)
                {
                    if (pstVqeConfig->stAnrCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stAnrCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER && pstVqeConfig->stAnrCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_MUSIC)
                    {
                        DBG_ERR(7398, "Dev%d Chn%d Anr not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stAnrCfg.eMode);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else
                    {
                        if (pstVqeConfig->stAnrCfg.eNrSpeed == E_MI_AUDIO_NR_SPEED_LOW) goto out3;
                        if (pstVqeConfig->stAnrCfg.eNrSpeed == E_MI_AUDIO_NR_SPEED_MID) goto out3;
                        if (pstVqeConfig->stAnrCfg.eNrSpeed == E_MI_AUDIO_NR_SPEED_HIGH) goto out3;
                        DBG_ERR(7407, "Dev%d Chn%d Anr speed only supports low/mid/high speed, current speed is [%d].\n", AiDevId, AiChn, pstVqeConfig->stAnrCfg.eNrSpeed);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                }
                else
                {
out3:
                    if (pstVqeConfig->bAgcOpen == 1 && pstVqeConfig->stAgcCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stAgcCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER && pstVqeConfig->stAgcCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_MUSIC)
                    {
                        DBG_ERR(7421, "Dev%d Chn%d Agc not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stAgcCfg.eMode);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else if (pstVqeConfig->bEqOpen == 1 && pstVqeConfig->stEqCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_DEFAULT && pstVqeConfig->stEqCfg.eMode != E_MI_AUDIO_ALGORITHM_MODE_USER)
                    {
                        DBG_ERR(7435, "Dev%d Chn%d Eq not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stEqCfg.eMode);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate != pstVqeConfig->s32WorkSampleRate)
                    {
                        DBG_ERR(7446, "Dev%d Chn%d Vqe does not support to change sample rate.\nYou can reset sample rate after disable                 Vqe.\n", AiDevId, AiChn);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet == 1 && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.u32ChnNum != pstVqeConfig->u32ChnNum)
                    {
                        DBG_ERR(7456, "Dev%d Chn%d Vqe does not support to change channel number.\nYou can reset sample rate after disable                 Vqe.\n", AiDevId, AiChn);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    else
                    {
                        switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                        {
                            case E_MI_AUDIO_SOUND_MODE_QUEUE:
                            case E_MI_AUDIO_SOUND_MODE_MONO:
                                u16ChanlNum = 1;
                                break;
                            case E_MI_AUDIO_SOUND_MODE_STEREO:
                                u16ChanlNum = 2;
                                break;
                            default:
                                u16ChanlNum = 0;
                                DBG_ERR(7462, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
                                DBG_ERR(7463, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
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
                                        DBG_ERR(7491, "Dev%d Chn%d failed to init src queue for Vqe Ai in.\n", AiDevId, u32ChnIdx);
                                        goto out6;
                                    }
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAoIn, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7499, "Dev%d Chn%d failed to init src queue for Vqe Ao in.\n", AiDevId, u32ChnIdx);
                                        goto out6;
                                    }
                                    s32Ret = _MI_AI_SrcInitForVqe(AiDevId, u32ChnIdx, pstVqeConfig->s32WorkSampleRate);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7506, "Dev%d Chn%d failed to init src for Vqe.\n", AiDevId, u32ChnIdx);
                                        goto out6;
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
                                        DBG_ERR(7528, "Dev%d Chn%d failed to init apc queue.\n", AiDevId, u32ChnIdx);
                                        goto out5;
                                    }
                                    s32Ret = _MI_AI_ApcInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7535, "Dev%d Chn%d failed to init apc.\n", AiDevId, u32ChnIdx);
                                        goto out5;
                                    }
                                    s32Ret = _MI_AI_ApcConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7542, "Dev%d Chn%d failed to config apc.\n", AiDevId, u32ChnIdx);
                                        goto out5;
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
                                        DBG_ERR(7564, "Dev%d Chn%d failed to init aec queue.\n", AiDevId, u32ChnIdx);
                                        goto out4;
                                    }
                                    s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7572, "Dev%d Chn%d failed to init aec ref queue.\n", AiDevId, u32ChnIdx);
                                        goto out4;
                                    }
                                    s32Ret = _MI_AI_AecInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7579, "Dev%d Chn%d failed to init aec.\n", AiDevId, u32ChnIdx);
                                        goto out4;
                                    }
                                    s32Ret = _MI_AI_AecConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7586, "Dev%d Chn%d failed to config aec.\n", AiDevId, u32ChnIdx);
                                        goto out4;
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
                                DBG_ERR(7609, "Dev%d Chn%d failed to set impl vqe attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
                            }
                            else
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));
                                }
                                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet = 1;
                                goto out8;
                            }
out4:
                            if (pstVqeConfig->bAecOpen != 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7630, "Dev%d Chn%d failed to deinit aec queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7636, "Dev%d Chn%d failed to deinit aec ref queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7642, "Dev%d Chn%d failed to deinit aec.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
                                goto out5;
                            }
out5:
                            if (pstVqeConfig->bAgcOpen != 0 || pstVqeConfig->bAnrOpen != 0 || pstVqeConfig->bEqOpen != 0 || pstVqeConfig->bHpfOpen != 0)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7657, "Dev%d Chn%d failed to deinit apc queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7663, "Dev%d Chn%d failed to deinit apc.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
                                goto out6;
                            }
out6:
                            if (pstVqeConfig->s32WorkSampleRate != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate)
                            {
                                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                                {
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAiIn);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7677, "Dev%d Chn%d failed to deinit src queue for Vqe Ai in.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueueForVqeAoIn);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7683, "Dev%d Chn%d failed to deinit src queue for Vqe Ao in.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_SrcDeinitForVqe(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7689, "Dev%d Chn%d failed to deinit src for Vqe.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe = 0;
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES_FOR_VQE);
                            }
                        }
                        else if (memcmp(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bHpfOpen, pstVqeConfig, 428) != 0)
                        {
                            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                            {
                                bCurApcEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bAgcOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bAnrOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bEqOpen != 0 || _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bHpfOpen != 0;
                                bNewApcEnable = pstVqeConfig->bAgcOpen != 0 || pstVqeConfig->bAnrOpen != 0 || pstVqeConfig->bEqOpen != 0 || pstVqeConfig->bHpfOpen != 0;
                                bCurAecEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig.bAecOpen;
                                bNewAecEnable = pstVqeConfig->bAecOpen;
                                if (bCurApcEnable != 0 || bNewApcEnable != 0)
                                {
                                    if (bCurApcEnable == 0 && bNewApcEnable == 1)
                                    {
                                        s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7726, "Dev%d Chn%d failed to init apc queue.\n", AiDevId, u32ChnIdx);
                                            bApcInitSuccess = 0;
                                            break;
                                        }
                                        s32Ret = _MI_AI_ApcInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7735, "Dev%d Chn%d failed to init apc.\n", AiDevId, u32ChnIdx);
                                            bApcInitSuccess = 0;
                                            break;
                                        }
                                        s32Ret = _MI_AI_ApcConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7744, "Dev%d Chn%d failed to config apc.\n", AiDevId, u32ChnIdx);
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
                                            DBG_ERR(7762, "Dev%d Chn%d failed to deinit apc queue.\n", AiDevId, u32ChnIdx);
                                            goto out8;
                                        }
                                        s32Ret = _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7770, "Dev%d Chn%d failed to deinit apc.\n", AiDevId, u32ChnIdx);
                                            goto out8;
                                        }
                                        _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
                                    }
                                    else if (bCurApcEnable == 1 && bNewApcEnable == 1)
                                    {
                                        s32Ret = _MI_AI_ApcConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7782, "Dev%d Chn%d failed to config apc.\n", AiDevId, u32ChnIdx);
                                            goto out8;
                                        }
                                    }
                                }
                                if (bCurAecEnable != 0 || bNewAecEnable != 0)
                                {
                                    if (bCurAecEnable == 0 && bNewAecEnable == 1)
                                    {
                                        s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7799, "Dev%d Chn%d failed to init aec queue.\n", AiDevId, u32ChnIdx);
                                            bAecInitSuccess = 0;
                                            break;
                                        }
                                        s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue, ((u32NumPerFrm * u32BitWidthByte) * u16ChanlNum) * 8);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7808, "Dev%d Chn%d failed to init aec ref queue.\n", AiDevId, u32ChnIdx);
                                            bAecInitSuccess = 0;
                                            break;
                                        }
                                        s32Ret = _MI_AI_AecInit(AiDevId, u32ChnIdx, pstVqeConfig);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7817, "Dev%d Chn%d failed to init aec.\n", AiDevId, u32ChnIdx);
                                            bAecInitSuccess = 0;
                                            break;
                                        }
                                        s32Ret = _MI_AI_AecConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7826, "Dev%d Chn%d failed to config aec.\n", AiDevId, u32ChnIdx);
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
                                            DBG_ERR(7844, "Dev%d Chn%d failed to deinit aec queue.\n", AiDevId, u32ChnIdx);
                                            goto out8;
                                        }
                                        s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7851, "Dev%d Chn%d failed to deinit aec ref queue.\n", AiDevId, u32ChnIdx);
                                            goto out8;
                                        }
                                        s32Ret = _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7859, "Dev%d Chn%d failed to deinit aec.\n", AiDevId, u32ChnIdx);
                                            goto out8;
                                        }
                                        _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
                                    }
                                    else if (bCurAecEnable == 1 && bNewAecEnable == 1)
                                    {
                                        s32Ret = _MI_AI_AecConfig(AiDevId, u32ChnIdx, pstVqeConfig);
                                        if (s32Ret != MI_SUCCESS)
                                        {
                                            DBG_ERR(7871, "Dev%d Chn%d failed to config aec.\n", AiDevId, u32ChnIdx);
                                            goto out7;
                                        }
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
                                    DBG_ERR(7889, "Dev%d Chn%d failed to set impl vqe attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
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
                                        DBG_ERR(7910, "Dev%d Chn%d failed to deinit apc queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_ApcDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7917, "Dev%d Chn%d failed to deinit apc.\n", AiDevId, u32ChnIdx);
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
                                        DBG_ERR(7932, "Dev%d Chn%d failed to deinit aec queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7938, "Dev%d Chn%d failed to deinit aec ref queue.\n", AiDevId, u32ChnIdx);
                                    }
                                    s32Ret = _MI_AI_AecDeinit(AiDevId, u32ChnIdx);
                                    if (s32Ret != MI_SUCCESS)
                                    {
                                        DBG_ERR(7945, "Dev%d Chn%d failed to deinit aec.\n", AiDevId, u32ChnIdx);
                                    }
                                }
                                _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
                            }
                        }
                        else
                        {
                            goto out8;
out7:
                            goto out8;
                        }
                    }
                }
            }
        }
    }
out8:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 7970, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 7970, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 7971, AiChn >= 0);
    MI_ASSERT("ai_api.c", 7971, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 7972, pstVqeConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(7979, "Dev%d has not been enabled.\n", AiDevId);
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

    MI_ASSERT("ai_api.c", 8019, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8019, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8020, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8020, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8028, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8035, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet != 1)
    {
        DBG_ERR(8042, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8079);
            printf("Dev%d Chn%d failed to enable vqe!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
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

    MI_ASSERT("ai_api.c", 8107, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8107, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8108, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8108, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8116, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8123, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet != 1)
    {
        DBG_ERR(8130, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8198);
            printf("Dev%d Chn%d failed to disable vqe!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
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

    MI_ASSERT("ai_api.c", 8225, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8225, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8226, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8226, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 8227, pstAencConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G711A && pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G711U && pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G726)
    {
        DBG_ERR(8238, "Invalid AencType[%d], Dev[%d]Chn[%d]!!!\n", pstAencConfig->eAencType, AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8245, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8252, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable != 0)
    {
        DBG_ERR(8259, "Dev%d Chn%d has been enabled aenc.\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8295);
            printf("Dev%d Chn%d failed to set aenc attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 8317, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8317, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8318, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8318, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 8319, pstAencConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8326, "Dev%d has not been enable.\n", AiDevId);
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

    MI_ASSERT("ai_api.c", 8363, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8363, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8364, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8364, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8372, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_WRN(8379, "Dev%d Chn%d is not enable\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet != 1)
    {
        DBG_WRN(8386, "Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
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
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
            case E_MI_AUDIO_SOUND_MODE_MONO:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(8399, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
                DBG_ERR(8400, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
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
                    DBG_ERR(8434, "Dev%d Chn%d failed to call _MI_AI_AencInit!!!\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8477);
            printf("Dev%d Chn%d failed to enable aenc!!!\n error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableAenc, 0, sizeof(MI_AI_DisableAenc_t));
        stDisableAenc.AiChn = AiChn;
        stDisableAenc.AiDevId = AiDevId;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_AENC, &stDisableAenc);
        if (s32Err != 0)
        {
            DBG_ERR(8493, "Dev%d Chn%d failed to disable aenc!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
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

    MI_ASSERT("ai_api.c", 8517, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8517, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8518, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8518, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8526, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_WRN(8533, "Dev%d Chn%d is not enable\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet != 1)
    {
        DBG_WRN(8540, "Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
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
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 8602, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8602, _MI_AI_GetDevNumOfChip() > AiDevId);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 0)
    {
        DBG_ERR(8608, "Dev%d has been enable!!!\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        s32Ret = MI_SYSCALL(MI_AI_CLR_PUB_ATTR, &AiDevId);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8616);
            printf("Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnStart = 0;
    MI_U32 u32ChnCnt = 0;
    MI_S8 szAecAiInFilePath[256];
    MI_S8 szAecAoInFilePath[256];
    MI_S8 szVqeInFilePath[256];
    MI_S8 szVqeOutFilePath[256];

    MI_ASSERT("ai_api.c", 8640, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8640, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8641, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8641, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 8642, pstSaveFileInfo != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable != 1)
    {
        s32Ret = MI_AI_ERR_NOT_PERM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == ((MI_U8)(pstSaveFileInfo->bCfg != 0)))
    {
        DBG_WRN(8654, "save file info function already %s.\n", _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg != 0 ? "enable" : "disable");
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
        u32ChnStart = u32ChnIdx;
        if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1)
        {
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
                    DBG_ERR(8694, "Open files failed\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    /* The next call may try again; the files that are open are closed below. */
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = 0;
                    u32ChnIdx = u32ChnStart;
                    break;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32FileSize = 0;
                u32ChnIdx++;
            }
        }
        if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 0)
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

    MI_ASSERT("ai_api.c", 8755, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8755, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8756, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8756, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8763, "Dev%d has not been enable.\n", AiDevId);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8792);
            printf("Dev%d Chn%d failed to set vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 8806, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8806, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8807, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8807, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 8808, ps32VolumeDb != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnControlRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8815, "Dev%d has not been enable.\n", AiDevId);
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

    MI_ASSERT("ai_api.c", 8861, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8861, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8862, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8862, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 8863, pstAedConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstAedConfig->eSensitivity > E_MI_AUDIO_AED_SEN_HIGH)
    {
        DBG_WRN(8887, "eSensitivity is invalid!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAedConfig->s32VadThresholdDb < -80 || pstAedConfig->s32VadThresholdDb > 0 || pstAedConfig->s32LsdThresholdDb < -80 || pstAedConfig->s32LsdThresholdDb > 0)
    {
        DBG_WRN(8898, "ThresholdDb is out of range!!!!ThresholdDb[%d,%d].\n", -80, 0);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstAedConfig->s32OperatingPoint < -10 || pstAedConfig->s32OperatingPoint > 10)
    {
        DBG_WRN(8907, "Operating point is out of range!!!!Operating point[%d,%d].\n", -10, 10);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8915, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(8922, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable != 0)
    {
        DBG_ERR(8929, "Dev%d Chn%d has been enabled aed.\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 8962);
            printf("Dev%d Chn%d failed to set aed attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 8984, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 8984, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 8985, AiChn >= 0);
    MI_ASSERT("ai_api.c", 8985, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 8986, pstAedConfig != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(8993, "Dev%d has not been enable.\n", AiDevId);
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

    MI_ASSERT("ai_api.c", 9030, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9030, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9031, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9031, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9040, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9047, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet != 1)
    {
        DBG_ERR(9054, "Dev%d Chn%d has not been set aed attr.\n", AiDevId, AiChn);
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
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
            case E_MI_AUDIO_SOUND_MODE_MONO:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(9067, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
                DBG_ERR(9068, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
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
                    DBG_ERR(9102, "Dev%d Chn%d failed to call _MI_AI_AedInit!!!\n", AiDevId, AiChn);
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
                        MI_AED_Uninit(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle);
                        _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle = NULL;
                    }
                }
                goto out;
            }
            _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_AED, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedEnable = 1;
            }
        }
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableAed, 0, sizeof(MI_AI_DisableAed_t));
        stDisableAed.AiDevId = AiDevId;
        stDisableAed.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_AED, &stDisableAed);
        if (s32Err != 0)
        {
            DBG_ERR(9149, "Dev%d Chn%d failed to disable aed!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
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

    MI_ASSERT("ai_api.c", 9173, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9173, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9174, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9174, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9183, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9190, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet != 1)
    {
        DBG_ERR(9197, "Dev%d Chn%d has not been set aed attribute.\n", AiDevId, AiChn);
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
                    MI_AED_Uninit(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle = NULL;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedEnable = 0;
                _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedAttrSet = 0;
            }
            _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AED);
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 9246);
            printf("Dev%d Chn%d failed to disable aed!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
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

    MI_ASSERT("ai_api.c", 9268, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9268, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9269, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9269, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 9270, pstAedResult != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9278, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9285, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet == 0)
    {
        DBG_ERR(9292, "Dev%d Chn%d Aed attr is not set!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable == 0)
    {
        DBG_ERR(9299, "Dev%d Chn%d Aed is not enable!!!\n", AiDevId, AiChn);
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

    if (AiDevId < 0 || AiDevId >= _MI_AI_GetDevNumOfChip() || AiChn < 0 || AiChn > 7)
    {
        DBG_ERR(9330, "Dev%d or Chn%d is invalid!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    if (AiAECSndChn < 0 || AiAECSndChn > 7 || _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt <= AiAECSndChn)
    {
        DBG_ERR(9335, "AiAECSndChn is invalid! AiAECSndChn = %u.\n", AiAECSndChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt <= AiAECSndChn || _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt <= AiChn)
    {
        DBG_ERR(9343, "AiAECSndChn or AiChn is invalid!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO)
    {
        DBG_ERR(9350, "Ext Aec function only support mono mode!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9357, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 0)
    {
        DBG_ERR(9364, "Dev%d Chn%d is enable, not support Ext Aec!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else
    {
        stSetExtAecChn.AiDevId = AiDevId;
        stSetExtAecChn.AiChn = AiChn;
        stSetExtAecChn.AiAECSndChn = AiAECSndChn;
        s32Ret = MI_SYSCALL(MI_AI_SET_EXT_AEC_CHN, &stSetExtAecChn);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 9376);
            printf("Dev%d Chn%d failed to set ext aec channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetSslInitAttr_t stSetSslInitAttr;

    MI_ASSERT("ai_api.c", 9408, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9408, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9409, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9409, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 9410, pstSslInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstSslInitAttr->u32MicDistance == 0)
    {
        DBG_ERR(9434, "SSL: Dev%d Chn%d mic distance is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9441, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9448, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable != 0)
    {
        DBG_ERR(9455, "Dev%d Chn%d has been enabled ssl.\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 9473);
            printf("Dev%d Chn%d failed to set ssl init attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 9496, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9496, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9497, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9497, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 9498, pstSslInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9505, "Dev%d has not been enable.\n", AiDevId);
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

    MI_ASSERT("ai_api.c", 9546, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9546, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9547, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9547, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 9548, pstSslConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if ((pstSslConfigAttr->s32DirectionFrameNum % 50) != 0 || pstSslConfigAttr->s32DirectionFrameNum == 0)
    {
        DBG_ERR(9573, "SSL: illeagl direction frame num!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9580, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9587, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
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
                memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
                stAudioSslConfig.temperature = pstSslConfigAttr->s32Temperature;
                stAudioSslConfig.noise_gate_dbfs = pstSslConfigAttr->s32NoiseGateDbfs;
                stAudioSslConfig.direction_frame_num = pstSslConfigAttr->s32DirectionFrameNum;
                handle = IaaSsl_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, (AudioSslConfig *)&stAudioSslConfig.temperature);
                if (handle == NULL)
                {
                    DBG_ERR(9613, "SSL: failed to set config attr!!!\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 9621);
            printf("Dev%d Chn%d failed to set ssl config attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioSslConfig stAudioSslConfig;

    MI_ASSERT("ai_api.c", 9647, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9647, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9648, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9648, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 9649, pstSslConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9657, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable == 1)
    {
        memset(&stAudioSslConfig, 0, sizeof(AudioSslConfig));
        s32Ret = IaaSsl_Get_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle, (AudioSslConfig *)&stAudioSslConfig.temperature);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSslConfigAttr, &stAudioSslConfig, sizeof(MI_AI_SslConfigAttr_t));
            goto out;
        }
        DBG_ERR(9674, "SSL: failed to get config attr!!!\n");
        s32Ret = MI_AI_ERR_SSL_ERR;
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

    MI_ASSERT("ai_api.c", 9710, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9710, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9711, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9711, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(9720, "SSL: only support stereo sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9727, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9734, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet != 1)
    {
        DBG_ERR(9741, "SSL: Dev%d Chn%d has not been set ssl init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet != 1)
    {
        DBG_ERR(9748, "SSL: Dev%d Chn%d has not been set ssl config attr!!!\n", AiDevId, AiChn);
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
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
            case E_MI_AUDIO_SOUND_MODE_MONO:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(9760, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
                DBG_ERR(9761, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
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
                    s32Ret = IaaSsl_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(9797, "IaaSsl_Free FAIL !!!!!!!!!!!!!!!!\n");
                        s32Ret = MI_AI_ERR_SSL_ERR;
                        goto out;
                    }
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSslWorkingBuf = NULL;
                }
            }
            else
            {
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable = 1;
                _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_SSL, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate, E_MI_AUDIO_SAMPLE_RATE_INVALID);
            }
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 9827);
            printf("Dev%d Chn%d failed to enable ssl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableSsl, 0, sizeof(MI_AI_DisableSsl_t));
        stDisableSsl.AiDevId = AiDevId;
        stDisableSsl.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_SSL, &stDisableSsl);
        if (s32Err != 0)
        {
            DBG_ERR(9843, "Dev%d Chn%d failed to disable ssl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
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

    MI_ASSERT("ai_api.c", 9866, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9866, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9867, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9867, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9875, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9882, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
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
                s32Ret = IaaSsl_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(9906, "IaaSsl_Free FAIL !!!!!!!!!!!!!!!!\n");
                    s32Ret = MI_AI_ERR_SSL_ERR;
                    goto out;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSslHandle = NULL;
            }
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 9932);
            printf("Dev%d Chn%d failed to disable ssl!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetSslDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32SslDoa)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 9954, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 9954, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 9955, AiChn >= 0);
    MI_ASSERT("ai_api.c", 9955, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 9956, ps32SslDoa != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(9964, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(9971, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet != 1)
    {
        DBG_ERR(9978, "SSL: Dev%d Chn%d has not been set ssl init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet != 1)
    {
        DBG_ERR(9985, "SSL: Dev%d Chn%d has not been set ssl config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable != 1)
    {
        DBG_ERR(9992, "Dev%d Chn%d has not been enabled ssl.\n", AiDevId, AiChn);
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

    MI_ASSERT("ai_api.c", 10031, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10031, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10032, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10032, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 10033, pstBfInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstBfInitAttr->u32MicDistance == 0)
    {
        DBG_ERR(10057, "BF: Dev%d Chn%d mic distance is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstBfInitAttr->u32ChanCnt != 2)
    {
        DBG_ERR(10064, "BF: Dev%d Chn%d channel count is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10071, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10078, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 10097);
            printf("Dev%d Chn%d failed to set bf init attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT("ai_api.c", 10120, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10120, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10121, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10121, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 10122, pstBfInitAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10129, "Dev%d has not been enable.\n", AiDevId);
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

    MI_ASSERT("ai_api.c", 10169, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10169, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10170, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10170, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 10171, pstBfConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (pstBfConfigAttr->s32NoiseSupressionMode < 0 || pstBfConfigAttr->s32NoiseSupressionMode > 15)
    {
        DBG_ERR(10196, "BF: Dev%d Chn%d noise supression mode is illegal!!! It must be (0 ~ 15).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstBfConfigAttr->s32NoiseEstimation != 0 && pstBfConfigAttr->s32NoiseEstimation != 1)
    {
        DBG_ERR(10203, "BF: Dev%d Chn%d noise estimation is illegal!!! It must be (0 ~ 1).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (pstBfConfigAttr->outputGain < 0 || pstBfConfigAttr->outputGain > (1.000000e+00f))
    {
        DBG_ERR(10211, "BF: Dev%d Chn%d output gain is illegal!!! It must be (0.0 ~ 1.0).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10219, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10226, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stSetBfConfigAttr, 0, sizeof(MI_AI_SetBfConfigAttr_t));
        stSetBfConfigAttr.AiDevId = AiDevId;
        stSetBfConfigAttr.AiChn = AiChn;
        stSetBfConfigAttr.u8Den = 100;
        stSetBfConfigAttr.u8Num = (unsigned int)(pstBfConfigAttr->outputGain * 100.0f);
        memcpy(&stSetBfConfigAttr.stBfConfigAttr.s32Temperature, pstBfConfigAttr, 12);
        s32Ret = MI_SYSCALL(MI_AI_SET_BF_CONFIG_ATTR, &stSetBfConfigAttr);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet = 1;
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr, pstBfConfigAttr, sizeof(MI_AI_BfConfigAttr_t));
            if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
            {
                memset(&stAudioBfConfig, 0, sizeof(AudioBfConfig));
                stAudioBfConfig.noise_estimation = pstBfConfigAttr->s32NoiseEstimation;
                stAudioBfConfig.noise_gate_dbfs = pstBfConfigAttr->s32NoiseGateDbfs;
                stAudioBfConfig.noise_supression_mode = pstBfConfigAttr->s32NoiseSupressionMode;
                stAudioBfConfig.output_gain = pstBfConfigAttr->outputGain;
                stAudioBfConfig.temperature = pstBfConfigAttr->s32Temperature;
                handle = IaaBf_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle, (AudioBfConfig *)&stAudioBfConfig.temperature);
                if (handle == NULL)
                {
                    DBG_ERR(10256, "BF: failed to set config attr!!!\n");
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
        }
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 10264);
            printf("Dev%d Chn%d failed to set bf config attr!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_GetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioBfConfig stAudioBfConfig;

    MI_ASSERT("ai_api.c", 10291, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10291, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10292, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10292, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    MI_ASSERT("ai_api.c", 10293, pstBfConfigAttr != NULL);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10300, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable == 1)
    {
        memset(&stAudioBfConfig, 0, sizeof(AudioBfConfig));
        s32Ret = IaaBf_Get_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle, (AudioBfConfig *)&stAudioBfConfig.temperature);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stBfConfigAttr, &stAudioBfConfig, sizeof(MI_AI_BfConfigAttr_t));
            goto out;
        }
        DBG_ERR(10317, "BF: failed to get config attr!!!\n");
        s32Ret = MI_AI_ERR_BF_ERR;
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

    MI_ASSERT("ai_api.c", 10354, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10354, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10355, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10355, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        DBG_ERR(10364, "Bf: only support stereo sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10371, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10378, "BF: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfInitAttrSet != 1)
    {
        DBG_ERR(10385, "BF: Dev%d Chn%d has not been set bf init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet != 1)
    {
        DBG_ERR(10392, "Bf: Dev%d Chn%d has not been set bf config attr!!!\n", AiDevId, AiChn);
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
            case E_MI_AUDIO_SOUND_MODE_QUEUE:
            case E_MI_AUDIO_SOUND_MODE_MONO:
                u16ChanlNum = 1;
                break;
            case E_MI_AUDIO_SOUND_MODE_STEREO:
                u16ChanlNum = 2;
                break;
            default:
                u16ChanlNum = 0;
                DBG_ERR(10404, "eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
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
                DBG_ERR(10405, "BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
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
                    s32Ret = IaaBf_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(10441, "IaaBf_Free FAIL !!!!!!!!!!!!!!!!\n");
                        s32Ret = MI_AI_ERR_BF_ERR;
                        goto out;
                    }
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle = NULL;
                }
                if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf);
                    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pBfWorkingBuf = NULL;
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 10482);
            printf("Dev%d Chn%d failed to enable bf!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableBf, 0, sizeof(MI_AI_DisableBf_t));
        stDisableBf.AiDevId = AiDevId;
        stDisableBf.AiChn = AiChn;
        s32Err = MI_SYSCALL(MI_AI_DISABLE_BF, &stDisableBf);
        if (s32Err != 0)
        {
            DBG_ERR(10498, "Dev%d Chn%d failed to disable bf!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Err);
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

    MI_ASSERT("ai_api.c", 10521, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10521, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10522, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10522, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10530, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10537, "BF: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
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
                s32Ret = IaaBf_Free(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(10562, "IaaBf_Free FAIL !!!!!!!!!!!!!!!!\n");
                    s32Ret = MI_AI_ERR_BF_ERR;
                    goto out;
                }
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBfHandle = NULL;
            }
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 10590);
            printf("Dev%d Chn%d failed to disable bf!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AI_SetBfAngle(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfAngle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetBfDoa_t stSetBfDoa;

    MI_ASSERT("ai_api.c", 10629, AiDevId >= 0);
    MI_ASSERT("ai_api.c", 10629, AiDevId < _MI_AI_GetDevNumOfChip());
    MI_ASSERT("ai_api.c", 10630, AiChn >= 0);
    MI_ASSERT("ai_api.c", 10630, _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > AiChn);
    if (s32BfAngle < -180 || s32BfAngle > 180)
    {
        DBG_ERR(10634, "s32BfDoa[%d] only supports -180~180 currently.\n", s32BfAngle);
        return MI_AI_ERR_NOT_SUPPORT;
    }
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnAlgorithmRwSem);
    if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1)
    {
        DBG_ERR(10646, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
    }
    else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1)
    {
        DBG_ERR(10653, "Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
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
        else if (_MI_PRINT_GetDebugLevel("ai") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 10671);
            printf("Dev%d Chn%d failed to set bf doa!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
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
