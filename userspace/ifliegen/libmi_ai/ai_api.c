#define MI_MODULE_NAME "ai"

#include <poll.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "mi_ai.h"
#include "ai_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "cam_os_wrapper.h"

#define MI_AI_OPEN                 _IOW('i', 0, MI_AI_OpenAttr_t)
#define MI_AI_CLOSE                _IOW('i', 1, MI_U16)
#define MI_AI_ATTACH_IF            _IOW('i', 2, MI_AI_AttachAttr_t)
#define MI_AI_GET_CHIP_DEV_NUM     _IOWR('i', 3, MI_U8)
#define MI_AI_GET_CHN_NUM_OF_DEV   _IOWR('i', 4, MI_AI_GetChnNumOfDev_t)
#define MI_AI_GET_DEV_ATTR         _IOWR('i', 5, MI_AI_OpenAttr_t)
#define MI_AI_ENABLE_CHN_GRP       _IOW('i', 6, MI_AI_EnableChnGrp_t)
#define MI_AI_DISABLE_CHN_GRP      _IOW('i', 7, MI_AI_DisableChnGrp_t)
#define MI_AI_SET_DPGA_GAIN        _IOW('i', 8, MI_AI_ChnGrpDpgaGain_t)
#define MI_AI_GET_DPGA_GAIN        _IOWR('i', 9, MI_AI_ChnGrpDpgaGain_t)
#define MI_AI_SET_MUTE             _IOW('i', 10, MI_AI_ChnGrpMuteStatus_t)
#define MI_AI_GET_MUTE             _IOWR('i', 11, MI_AI_ChnGrpMuteStatus_t)
#define MI_AI_SET_IF_GAIN          _IOW('i', 12, MI_AI_IfGain_t)
#define MI_AI_GET_IF_GAIN          _IOWR('i', 13, MI_AI_IfGain_t)
#define MI_AI_SET_I2S_CONFIG       _IOW('i', 14, MI_AI_I2sConfig_t)
#define MI_AI_GET_I2S_CONFIG       _IOWR('i', 15, MI_AI_I2sConfig_t)
#define MI_AI_GET_CHN_GRP_BUF_INFO _IOWR('i', 16, MI_AI_ChnGrpBufInfo_t)
#define MI_AI_GET_CHN_GRP_ENABLE   _IOWR('i', 17, MI_AI_ChnGrpEnableStatus_t)
#define MI_AI_SET_IF_MUTE          _IOW('i', 18, MI_AI_IfMute_t)
#define MI_AI_GET_IF_MUTE          _IOWR('i', 19, MI_AI_IfMute_t)
#define MI_AI_OPEN_WITH_CFG_FILE   _IOW('i', 20, MI_AI_DevConfigFilePath_t)

#define MI_AI_MAX_IF_NUM         (8)
#define MI_AI_INVALID_CHNGRP_NUM (0xFF)
#define MI_AI_WAIT_SLICE_MS      (20)

#define MI_AI_SOC_ID(AiDevId) ((MI_U32)(AiDevId) >> 16)
#define MI_AI_DEV_ID(AiDevId) ((AiDevId) & 0xFF)

#define MI_AI_IS_PASSTHROUGH_DEV(u16DevId) \
    ((u16DevId) == MI_AUDIO_PASSTHROUGH_DEV_1 || (u16DevId) == MI_AUDIO_PASSTHROUGH_DEV_2)

#define MI_AI_CHECK_DEVID(u16DevId)                                                                                 \
    do                                                                                                              \
    {                                                                                                               \
        MI_U8 __u8DevNum__ = _MI_AI_GetDevNumOfChip();                                                              \
        if ((u16DevId) >= __u8DevNum__ && !MI_AI_IS_PASSTHROUGH_DEV(u16DevId))                                      \
        {                                                                                                           \
            DBG_ERR("[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, __LINE__, u16DevId,     \
                    __u8DevNum__ - 1);                                                                              \
            return MI_AI_ERR_INVALID_DEVID;                                                                         \
        }                                                                                                           \
    } while (0)

#define MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId)                                                        \
    do                                                                                                              \
    {                                                                                                               \
        if ((u8ChnGrpId) >= _MI_AI_GetChnNumOfDev(u16SocId, u16DevId))                                              \
        {                                                                                                           \
            DBG_ERR("[%s:%d] invalid channel id[%d], support channel id[0, %d].\n", __func__, __LINE__, u8ChnGrpId, \
                    _MI_AI_GetChnNumOfDev(u16SocId, u16DevId) - 1);                                                 \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                                      \
        }                                                                                                           \
    } while (0)

#define MI_AI_CHECK_CHNGRPID_OR_ECHO(u16SocId, u16DevId, u8ChnGrpId)                                                \
    do                                                                                                              \
    {                                                                                                               \
        if ((u8ChnGrpId) >= _MI_AI_GetChnNumOfDev(u16SocId, u16DevId) && (u8ChnGrpId) != MI_AI_ECHO_CHN_GROUP_ID)   \
        {                                                                                                           \
            DBG_ERR("[%s:%d] invalid channel id[%d], support channel id[0, %d] or [%d].\n", __func__, __LINE__,     \
                    u8ChnGrpId, _MI_AI_GetChnNumOfDev(u16SocId, u16DevId) - 1, MI_AI_ECHO_CHN_GROUP_ID);            \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                                      \
        }                                                                                                           \
    } while (0)

#define MI_AI_CHECK_POINTER(ptr)       \
    do                                 \
    {                                  \
        if (NULL == (ptr))             \
        {                              \
            return MI_AI_ERR_NULL_PTR; \
        }                              \
    } while (0)

#define MI_AI_CHECK_INIT()                  \
    do                                      \
    {                                       \
        if (NULL == gp_pIfStatus)           \
        {                                   \
            return MI_AI_ERR_SYS_NOTREADY;  \
        }                                   \
    } while (0)

#define MI_AI_CHECK_IF(enAiIf)                                     \
    do                                                             \
    {                                                              \
        if ((enAiIf) <= E_MI_AI_IF_NONE || (enAiIf) >= E_MI_AI_IF_MAX) \
        {                                                          \
            return MI_AI_ERR_ILLEGAL_PARAM;                        \
        }                                                          \
    } while (0)

typedef struct
{
    struct CamOsListHead_t bufListEntry;
    MI_U64 u64BufSeq;
    MI_SYS_BUF_HANDLE bufHandle;
    void *pBufVirAddr;
    MI_U32 u32BufSize;
} _MI_AI_BufInfo_t;

typedef struct
{
    MI_U64 u64RecordSeq;
    struct CamOsListHead_t stBufList;
    CamOsRwsem_t stChnRwSem;
    CamOsMutex_t stReadMutex;
    MI_S32 s32ChnFd;
    MI_BOOL bWaiting;
    MI_BOOL bDisabling;
    FILE *pMicDumpFile[MI_AI_MAX_CHN_NUM];
    FILE *pEchoDumpFile[MI_AI_MAX_CHN_NUM];
    FILE *pMicDumpOutPutFile[MI_AI_MAX_CHN_NUM];
    FILE *pEchoDumpOutPutFile[MI_AI_MAX_CHN_NUM];
} _MI_AI_ChnGroupIfStatus_t;

typedef struct
{
    _MI_AI_ChnGroupIfStatus_t astChnGroupIfStatus[MI_AI_MAX_CHN_NUM];
} _MI_AI_DevIfStatus_t;


static _MI_AI_DevIfStatus_t *gp_pIfStatus = NULL;

MI_MODULE_DEFINE()

static MI_U8 _MI_AI_GetDevNumOfChip(void)
{
    static MI_U8 s_u8ChipDevNum = 0;
    MI_S32 s32Ret;
    MI_U16 u16SocId = 0;

    if (0 == s_u8ChipDevNum)
    {
        s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_CHIP_DEV_NUM, &s_u8ChipDevNum);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("MI AI Can not get AI dev num of this chip.\n");
        }
    }

    return s_u8ChipDevNum;
}

static MI_U8 _MI_AI_GetChnNumOfDev(MI_U16 u16SocId, MI_U16 u16DevId)
{
    MI_S32 s32Ret;
    MI_AI_GetChnNumOfDev_t stGetChnNumOfDev;

    if (u16DevId >= _MI_AI_GetDevNumOfChip())
    {
        return MI_AI_INVALID_CHNGRP_NUM;
    }

    memset(&stGetChnNumOfDev, 0, sizeof(stGetChnNumOfDev));
    stGetChnNumOfDev.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_CHN_NUM_OF_DEV, &stGetChnNumOfDev);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI Can not get channel num of dev.\n");
    }

    return stGetChnNumOfDev.u8ChnNumOfDev;
}

static MI_S32 _MI_AI_InitGlobalData(void)
{
    MI_U32 u32DeviceIdx;
    MI_U32 u32DeviceNum;
    MI_U32 u32ChnGrpIdx;
    _MI_AI_DevIfStatus_t *pIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;

    if (NULL == gp_pIfStatus)
    {
        u32DeviceNum = _MI_AI_GetDevNumOfChip();
        if (0 == u32DeviceNum)
        {
            return MI_AI_ERR_SYS_NOTREADY;
        }

        pIfStatus = (_MI_AI_DevIfStatus_t *)CamOsMemAlloc(sizeof(_MI_AI_DevIfStatus_t) * u32DeviceNum);
        if (NULL == pIfStatus)
        {
            DBG_ERR("Failed to alloc memory for AI global interface data.\n");
            return MI_AI_ERR_NOMEM;
        }

        memset(pIfStatus, 0, sizeof(_MI_AI_DevIfStatus_t) * u32DeviceNum);

        for (u32DeviceIdx = 0; u32DeviceIdx < u32DeviceNum; u32DeviceIdx++)
        {
            for (u32ChnGrpIdx = 0; u32ChnGrpIdx < MI_AI_MAX_CHN_NUM; u32ChnGrpIdx++)
            {
                pChnIfStatus = &pIfStatus[u32DeviceIdx].astChnGroupIfStatus[u32ChnGrpIdx];
                CamOsRwsemInit(&pChnIfStatus->stChnRwSem);
                CamOsMutexInit(&pChnIfStatus->stReadMutex);
                CAM_OS_INIT_LIST_HEAD(&pChnIfStatus->stBufList);
                pChnIfStatus->s32ChnFd = -1;
            }
        }

        if (!__sync_bool_compare_and_swap(&gp_pIfStatus, NULL, pIfStatus))
        {
            CamOsMemRelease(pIfStatus);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_InfGetFd(MI_U16 u16SocId, MI_U16 u16DevId, MI_AI_CHN u8AiChnGrpId)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd;
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_AI_DevIfStatus_t *pDevIfStatus;

    if (u16DevId >= _MI_AI_GetDevNumOfChip())
    {
        return MI_AI_ERR_INVALID_DEVID;
    }

    if (u8AiChnGrpId >= _MI_AI_GetChnNumOfDev(u16SocId, u16DevId))
    {
        return MI_AI_ERR_INVALID_CHNGRPID;
    }

    pDevIfStatus = &gp_pIfStatus[u16DevId];

    if (-1 == pDevIfStatus->astChnGroupIfStatus[u8AiChnGrpId].s32ChnFd)
    {
        stChnPort.eModId    = E_MI_MODULE_ID_AI;
        stChnPort.u32DevId  = u16DevId;
        stChnPort.u32ChnId  = u8AiChnGrpId;
        stChnPort.u32PortId = 0;
        s32Ret              = MI_SYS_GetFd(&stChnPort, &s32Fd);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("MI AI device %d Chn%d failed to open fd, ret %x.\n", u16DevId, u8AiChnGrpId, s32Ret);
            return s32Ret;
        }

        pDevIfStatus->astChnGroupIfStatus[u8AiChnGrpId].s32ChnFd = s32Fd;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_OpenDumpFile(MI_U16 u16SocId, MI_U16 u16DevId, MI_U8 u8ChnGrpId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32MicChnIdx;
    MI_U32 u32EchoChnIdx;
    char *pEnvValue = NULL;
    char tmpDumpFileName[512];
    char soundModeStr[32] = {0};
    MI_AI_OpenAttr_t stGetDevAttr;
    MI_AI_ChnGrpBufInfo_t stGetChnGrpBufInfo;
    _MI_AI_DevIfStatus_t *pDevIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;

    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);

    pDevIfStatus = &gp_pIfStatus[u16DevId];
    pChnIfStatus = &pDevIfStatus->astChnGroupIfStatus[u8ChnGrpId];

    pEnvValue = getenv("MI_AI_DUMP_ENABLE");
    if ((NULL != pEnvValue) && (0 != pEnvValue[0]) && (1 == atoi(pEnvValue)))
    {
        pEnvValue = getenv("MI_AI_DUMP_PATH");
        if ((NULL != pEnvValue) && (0 != pEnvValue[0]))
        {
            memset(&stGetDevAttr, 0, sizeof(stGetDevAttr));
            stGetDevAttr.u16DevId = u16DevId;
            s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_DEV_ATTR, &stGetDevAttr);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("MI AI device %d failed to get device attr.\n", u16DevId);
                return s32Ret;
            }

            memset(&stGetChnGrpBufInfo, 0, sizeof(stGetChnGrpBufInfo));
            stGetChnGrpBufInfo.u16DevId = u16DevId;
            s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_CHN_GRP_BUF_INFO, &stGetChnGrpBufInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("MI AI device %d failed to get chn grp buf info.\n", u16DevId);
                return s32Ret;
            }

            if (0 != stGetChnGrpBufInfo.u8IfChnCntOfBuf)
            {
                memset(soundModeStr, 0, sizeof(soundModeStr));
                strcpy(soundModeStr, "Mono");

                for (u32MicChnIdx = 0; u32MicChnIdx < stGetChnGrpBufInfo.u8IfChnCntOfBuf; u32MicChnIdx++)
                {
                    memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                    snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AI_Dev%dChnGrp%d_%dK_%s_Mic_%d.pcm",
                             pEnvValue, u16DevId, u8ChnGrpId, stGetDevAttr.stAttr.enSampleRate / 1000, "Mono",
                             u32MicChnIdx);
                    pChnIfStatus->pMicDumpFile[u32MicChnIdx] = fopen(tmpDumpFileName, "w+");
                    if (NULL == pChnIfStatus->pMicDumpFile[u32MicChnIdx])
                    {
                        DBG_ERR("MI AI device %d Chn%d failed to open mic_%d dump pcm file, Path[%s] \n", u16DevId,
                                u8ChnGrpId, u32MicChnIdx, pEnvValue);
                    }
                }

                if (stGetChnGrpBufInfo.bInterleaved)
                {
                    memset(soundModeStr, 0, sizeof(soundModeStr));
                    switch (stGetChnGrpBufInfo.u8IfChnCntOfBuf)
                    {
                        case 1:
                        {
                            strcpy(soundModeStr, "Mono");
                            break;
                        }

                        case 2:
                        {
                            strcpy(soundModeStr, "Stereo");
                            break;
                        }

                        case 4:
                        {
                            strcpy(soundModeStr, "4Ch");
                            break;
                        }

                        case 6:
                        {
                            strcpy(soundModeStr, "6Ch");
                            break;
                        }

                        case 8:
                        {
                            strcpy(soundModeStr, "8Ch");
                            break;
                        }

                        default:
                        {
                            strcpy(soundModeStr, "Unknown");
                            break;
                        }
                    }

                    memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                    snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1,
                             "%s/MI_AI_Dev%dChnGrp%d_%dK_Mic_Output_%s.pcm", pEnvValue, u16DevId, u8ChnGrpId,
                             stGetDevAttr.stAttr.enSampleRate / 1000, soundModeStr);
                    pChnIfStatus->pMicDumpOutPutFile[0] = fopen(tmpDumpFileName, "w+");
                    if (NULL == pChnIfStatus->pMicDumpOutPutFile[0])
                    {
                        DBG_ERR("MI AI device %d Chn%d failed to open mic_output dump pcm file, Path[%s] \n", u16DevId,
                                u8ChnGrpId, pEnvValue);
                    }
                }
                else
                {
                    memset(soundModeStr, 0, sizeof(soundModeStr));
                    strcpy(soundModeStr, "Mono");
                    for (u32MicChnIdx = 0; u32MicChnIdx < stGetChnGrpBufInfo.u8IfChnCntOfBuf; u32MicChnIdx++)
                    {
                        memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                        snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1,
                                 "%s/MI_AI_Dev%dChnGrp%d_%dK_Mic_Output%d_%s.pcm", pEnvValue, u16DevId, u8ChnGrpId,
                                 stGetDevAttr.stAttr.enSampleRate / 1000, u32MicChnIdx, soundModeStr);
                        pChnIfStatus->pMicDumpOutPutFile[u32MicChnIdx] = fopen(tmpDumpFileName, "w+");
                        if (NULL == pChnIfStatus->pMicDumpOutPutFile[u32MicChnIdx])
                        {
                            DBG_ERR("MI AI device %d Chn%d failed to open mic_output_%d dump pcm file, Path[%s] \n",
                                    u16DevId, u8ChnGrpId, u32MicChnIdx, pEnvValue);
                        }
                    }
                }
            }

            if (0 != stGetChnGrpBufInfo.u8EchoChnCntOfBuf)
            {
                memset(soundModeStr, 0, sizeof(soundModeStr));
                strcpy(soundModeStr, "Mono");

                for (u32EchoChnIdx = 0; u32EchoChnIdx < stGetChnGrpBufInfo.u8EchoChnCntOfBuf; u32EchoChnIdx++)
                {
                    memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                    snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AI_Dev%dChn%d_%dK_%s_Echo_%d.pcm",
                             pEnvValue, u16DevId, u8ChnGrpId, stGetDevAttr.stAttr.enSampleRate / 1000, "Mono",
                             u32EchoChnIdx);
                    pChnIfStatus->pEchoDumpFile[u32EchoChnIdx] = fopen(tmpDumpFileName, "w+");
                    if (NULL == pChnIfStatus->pEchoDumpFile[u32EchoChnIdx])
                    {
                        DBG_ERR("MI AI device %d Chn%d failed to open echo_%d dump pcm file, Path[%s] \n", u16DevId,
                                u8ChnGrpId, u32EchoChnIdx, pEnvValue);
                    }
                }

                if (stGetChnGrpBufInfo.bInterleaved)
                {
                    memset(soundModeStr, 0, sizeof(soundModeStr));
                    switch (stGetChnGrpBufInfo.u8EchoChnCntOfBuf)
                    {
                        case 1:
                        {
                            strcpy(soundModeStr, "Mono");
                            break;
                        }

                        case 2:
                        {
                            strcpy(soundModeStr, "Stereo");
                            break;
                        }

                        case 4:
                        {
                            strcpy(soundModeStr, "4Ch");
                            break;
                        }

                        case 6:
                        {
                            strcpy(soundModeStr, "6Ch");
                            break;
                        }

                        case 8:
                        {
                            strcpy(soundModeStr, "8Ch");
                            break;
                        }

                        default:
                        {
                            strcpy(soundModeStr, "Unknown");
                            break;
                        }
                    }

                    memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                    snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AI_Dev%dChn%d_%dK_Echo_Output_%s.pcm",
                             pEnvValue, u16DevId, u8ChnGrpId, stGetDevAttr.stAttr.enSampleRate / 1000, soundModeStr);
                    pChnIfStatus->pEchoDumpOutPutFile[0] = fopen(tmpDumpFileName, "w+");
                    if (NULL == pChnIfStatus->pEchoDumpOutPutFile[0])
                    {
                        DBG_ERR("MI AI device %d Chn%d failed to open echo_output dump pcm file, Path[%s] \n", u16DevId,
                                u8ChnGrpId, pEnvValue);
                    }
                }
                else
                {
                    memset(soundModeStr, 0, sizeof(soundModeStr));
                    strcpy(soundModeStr, "Mono");
                    for (u32EchoChnIdx = 0; u32EchoChnIdx < stGetChnGrpBufInfo.u8EchoChnCntOfBuf; u32EchoChnIdx++)
                    {
                        memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                        snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1,
                                 "%s/MI_AI_Dev%dChn%d_%dK_Echo_Output_%d_%s.pcm", pEnvValue, u16DevId, u8ChnGrpId,
                                 stGetDevAttr.stAttr.enSampleRate / 1000, u32EchoChnIdx, soundModeStr);
                        pChnIfStatus->pEchoDumpOutPutFile[u32EchoChnIdx] = fopen(tmpDumpFileName, "w+");
                        if (NULL == pChnIfStatus->pEchoDumpOutPutFile[u32EchoChnIdx])
                        {
                            DBG_ERR("MI AI device %d Chn%d failed to open echo_output_%d dump pcm file, Path[%s] \n",
                                    u16DevId, u8ChnGrpId, u32EchoChnIdx, pEnvValue);
                        }
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_CloseDumpFile(MI_U16 u16SocId, MI_U16 u16DevId, MI_AI_CHN u8AiChnGrpId)
{
    MI_U32 u32MicChnIdx;
    MI_U32 u32EchoChnIdx;
    _MI_AI_DevIfStatus_t *pDevIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;

    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8AiChnGrpId);

    pDevIfStatus = &gp_pIfStatus[u16DevId];
    pChnIfStatus = &pDevIfStatus->astChnGroupIfStatus[u8AiChnGrpId];

    for (u32MicChnIdx = 0; u32MicChnIdx < MI_AI_MAX_CHN_NUM; u32MicChnIdx++)
    {
        if (NULL != pChnIfStatus->pMicDumpFile[u32MicChnIdx])
        {
            if (0 != fclose(pChnIfStatus->pMicDumpFile[u32MicChnIdx]))
            {
                DBG_ERR("Failed to close mic dump file\n");
            }
            pChnIfStatus->pMicDumpFile[u32MicChnIdx] = NULL;
        }

        if (NULL != pChnIfStatus->pMicDumpOutPutFile[u32MicChnIdx])
        {
            if (0 != fclose(pChnIfStatus->pMicDumpOutPutFile[u32MicChnIdx]))
            {
                DBG_ERR("Failed to close mic dump output file\n");
            }
            pChnIfStatus->pMicDumpOutPutFile[u32MicChnIdx] = NULL;
        }
    }

    for (u32EchoChnIdx = 0; u32EchoChnIdx < MI_AI_MAX_CHN_NUM; u32EchoChnIdx++)
    {
        if (NULL != pChnIfStatus->pEchoDumpFile[u32EchoChnIdx])
        {
            if (0 != fclose(pChnIfStatus->pEchoDumpFile[u32EchoChnIdx]))
            {
                DBG_ERR("Failed to close echo dump file\n");
            }
            pChnIfStatus->pEchoDumpFile[u32EchoChnIdx] = NULL;
        }

        if (NULL != pChnIfStatus->pEchoDumpOutPutFile[u32EchoChnIdx])
        {
            if (0 != fclose(pChnIfStatus->pEchoDumpOutPutFile[u32EchoChnIdx]))
            {
                DBG_ERR("Failed to close echo dump output file\n");
            }
            pChnIfStatus->pEchoDumpOutPutFile[u32EchoChnIdx] = NULL;
        }
    }

    return MI_SUCCESS;
}

static MI_U64 _MI_AI_GetTimeMs(void)
{
    struct timespec stNow;

    clock_gettime(CLOCK_MONOTONIC, &stNow);

    return (MI_U64)stNow.tv_sec * 1000 + stNow.tv_nsec / 1000000;
}

static MI_S32 _MI_AI_WaitData(_MI_AI_ChnGroupIfStatus_t *pChnIfStatus, MI_S32 s32TimeoutMs)
{
    struct pollfd stPollFd;
    MI_U64 u64Start = _MI_AI_GetTimeMs();
    MI_U64 u64Passed;
    MI_S32 s32WaitMs;
    MI_S32 s32PollRet;

    stPollFd.fd     = pChnIfStatus->s32ChnFd;
    stPollFd.events = POLLIN;

    while (1)
    {
        s32WaitMs = MI_AI_WAIT_SLICE_MS;
        if (-1 != s32TimeoutMs)
        {
            u64Passed = _MI_AI_GetTimeMs() - u64Start;
            if (u64Passed >= s32TimeoutMs)
            {
                return MI_AI_ERR_NOBUF;
            }
            if (s32TimeoutMs - u64Passed < s32WaitMs)
            {
                s32WaitMs = s32TimeoutMs - u64Passed;
            }
        }

        pChnIfStatus->bWaiting = TRUE;
        CamOsRwsemUpWrite(&pChnIfStatus->stChnRwSem);
        s32PollRet = poll(&stPollFd, 1, s32WaitMs);
        CamOsRwsemDownWrite(&pChnIfStatus->stChnRwSem);
        pChnIfStatus->bWaiting = FALSE;

        if (pChnIfStatus->bDisabling)
        {
            return MI_AI_ERR_NOT_ENABLED;
        }
        if (0 != s32PollRet)
        {
            return s32PollRet > 0 ? MI_SUCCESS : MI_AI_ERR_NOBUF;
        }
    }
}

static MI_U32 _MI_AI_Foramt2Bytes(MI_AUDIO_Format_e enFormat)
{
    MI_U32 u32Bytes;

    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
        {
            u32Bytes = 2;
            break;
        }

        case E_MI_AUDIO_FORMAT_PCM_S24_LE:
        {
            u32Bytes = 3;
            break;
        }

        case E_MI_AUDIO_FORMAT_PCM_S32_LE:
        {
            u32Bytes = 4;
            break;
        }

        default:
        {
            u32Bytes = 0xFF;
            break;
        }
    }

    return u32Bytes;
}

MI_S32 MI_AI_Open(MI_AUDIO_DEV AiDevId, const MI_AI_Attr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_AI_OpenAttr_t stOpenAttr;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_POINTER(pstAttr);

    memset(&stOpenAttr, 0, sizeof(stOpenAttr));
    stOpenAttr.u16DevId = u16DevId;
    stOpenAttr.stAttr   = *pstAttr;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_OPEN, &stOpenAttr);

    return s32Ret;
}

MI_S32 MI_AI_GetAttr(MI_AUDIO_DEV AiDevId, MI_AI_Attr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_AI_OpenAttr_t stDevAttr;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_POINTER(pstAttr);

    memset(&stDevAttr, 0, sizeof(stDevAttr));
    stDevAttr.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_DEV_ATTR, &stDevAttr);
    if (MI_SUCCESS == s32Ret)
    {
        *pstAttr = stDevAttr.stAttr;
    }

    return s32Ret;
}

MI_S32 MI_AI_Close(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_CLOSE, &u16DevId);

    return s32Ret;
}

MI_S32 MI_AI_AttachIf(MI_AUDIO_DEV AiDevId, const MI_AI_If_e aenAiIfs[], MI_U8 u8AiIfSize)
{
    MI_S32 s32Ret;
    MI_AI_AttachAttr_t stAttachAttr;
    MI_U8 u8MutilChnSettingIdx;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_POINTER(aenAiIfs);

    if (0 == u8AiIfSize || u8AiIfSize > MI_AI_MAX_IF_NUM)
    {
        DBG_ERR("u8AiIfSize is greater than the maximum number of slots supported by the MI AI device %d.\n", u16DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    memset(&stAttachAttr, 0, sizeof(stAttachAttr));
    stAttachAttr.u16DevId   = u16DevId;
    stAttachAttr.u8AiIfSize = u8AiIfSize;
    for (u8MutilChnSettingIdx = 0; u8MutilChnSettingIdx < u8AiIfSize; u8MutilChnSettingIdx++)
    {
        if (aenAiIfs[u8MutilChnSettingIdx] < E_MI_AI_IF_NONE || aenAiIfs[u8MutilChnSettingIdx] >= E_MI_AI_IF_MAX)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        stAttachAttr.aenAiIfs[u8MutilChnSettingIdx] = aenAiIfs[u8MutilChnSettingIdx];
    }
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_ATTACH_IF, &stAttachAttr);

    return s32Ret;
}

MI_S32 MI_AI_OpenWithCfgFile(MI_AUDIO_DEV AiDevId, const char *pCfgPath)
{
    MI_S32 s32Ret;
    MI_AI_DevConfigFilePath_t stDevConfigFilePath;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_POINTER(pCfgPath);

    if (strlen(pCfgPath) >= sizeof(stDevConfigFilePath.u8ConfigFilePath))
    {
        DBG_ERR("The length of pCfgPath is out of size.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    memset(&stDevConfigFilePath, 0, sizeof(stDevConfigFilePath));
    stDevConfigFilePath.u16DevId = u16DevId;
    strcpy((char *)stDevConfigFilePath.u8ConfigFilePath, pCfgPath);
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_OPEN_WITH_CFG_FILE, &stDevConfigFilePath);

    return s32Ret;
}

MI_S32 MI_AI_EnableChnGroup(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId)
{
    MI_S32 s32Ret;
    MI_AI_EnableChnGrp_t stEnableChnGrp;
    _MI_AI_DevIfStatus_t *pDevIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);

    MI_AI_CHECK_INIT();
    pDevIfStatus = &gp_pIfStatus[u16DevId];
    pChnIfStatus = &pDevIfStatus->astChnGroupIfStatus[u8ChnGrpId];

    CamOsRwsemDownWrite(&pChnIfStatus->stChnRwSem);

    memset(&stEnableChnGrp, 0, sizeof(stEnableChnGrp));
    stEnableChnGrp.u16DevId   = u16DevId;
    stEnableChnGrp.u8ChnGrpId = u8ChnGrpId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_ENABLE_CHN_GRP, &stEnableChnGrp);
    if (MI_SUCCESS == s32Ret && -1 == pChnIfStatus->s32ChnFd)
    {
        pChnIfStatus->u64RecordSeq = 0;
        CAM_OS_INIT_LIST_HEAD(&pChnIfStatus->stBufList);

        s32Ret = _MI_AI_InfGetFd(u16SocId, u16DevId, u8ChnGrpId);
        if (MI_SUCCESS == s32Ret)
        {
            _MI_AI_OpenDumpFile(u16SocId, u16DevId, u8ChnGrpId);
        }
        else
        {
            MI_AI_DisableChnGrp_t stDisableChnGrp;

            memset(&stDisableChnGrp, 0, sizeof(stDisableChnGrp));
            stDisableChnGrp.u16DevId   = u16DevId;
            stDisableChnGrp.u8ChnGrpId = u8ChnGrpId;
            MI_SYSCALL(u16SocId, MI_AI_DISABLE_CHN_GRP, &stDisableChnGrp);
        }
    }
    else if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI device %d Chn%d failed to enable channel, error number:0x%x.\n", u16DevId, u8ChnGrpId, s32Ret);
    }

    CamOsRwsemUpWrite(&pChnIfStatus->stChnRwSem);

    return s32Ret;
}

MI_S32 MI_AI_DupChnGroup(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId)
{
    return MI_AI_EnableChnGroup(AiDevId, u8ChnGrpId);
}

MI_S32 MI_AI_DisableChnGroup(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId)
{
    MI_S32 s32Ret;
    MI_AI_DisableChnGrp_t stDisableChnGrp;
    _MI_AI_DevIfStatus_t *pDevIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;
    _MI_AI_BufInfo_t *pRecordBuf;
    _MI_AI_BufInfo_t *pstTmpRecordBuf;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);

    MI_AI_CHECK_INIT();
    pDevIfStatus = &gp_pIfStatus[u16DevId];
    pChnIfStatus = &pDevIfStatus->astChnGroupIfStatus[u8ChnGrpId];

    CamOsRwsemDownWrite(&pChnIfStatus->stChnRwSem);
    pChnIfStatus->bDisabling = TRUE;
    while (pChnIfStatus->bWaiting)
    {
        CamOsRwsemUpWrite(&pChnIfStatus->stChnRwSem);
        CamOsUsSleep(1000);
        CamOsRwsemDownWrite(&pChnIfStatus->stChnRwSem);
    }

    memset(&stDisableChnGrp, 0, sizeof(stDisableChnGrp));
    stDisableChnGrp.u16DevId   = u16DevId;
    stDisableChnGrp.u8ChnGrpId = u8ChnGrpId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_DISABLE_CHN_GRP, &stDisableChnGrp);
    if (MI_SUCCESS == s32Ret)
    {
        if (-1 != pChnIfStatus->s32ChnFd)
        {
            MI_SYS_CloseFd(pChnIfStatus->s32ChnFd);
            pChnIfStatus->s32ChnFd = -1;
        }

        _MI_AI_CloseDumpFile(u16SocId, u16DevId, u8ChnGrpId);
        pChnIfStatus->u64RecordSeq = 0;

        if (!CAM_OS_LIST_EMPTY_CAREFUL(&pChnIfStatus->stBufList))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pRecordBuf, pstTmpRecordBuf, &pChnIfStatus->stBufList, bufListEntry)
            {
                DBG_WRN("Unrelease Buf List:\n");
                DBG_WRN("MI AI device %d ChnGrp %d, buf seq[%llx], buf handle[%llx], buf vir addr[%p], buf size[%d].\n",
                        u16DevId, u8ChnGrpId, pRecordBuf->u64BufSeq, pRecordBuf->bufHandle, pRecordBuf->pBufVirAddr,
                        pRecordBuf->u32BufSize);
                CAM_OS_LIST_DEL(&pRecordBuf->bufListEntry);
                CamOsMemRelease(pRecordBuf);
            }
        }
        CAM_OS_LIST_DEL_INIT(&pChnIfStatus->stBufList);
    }
    else
    {
        DBG_ERR("MI AI device %d ChnGrp %d failed to disable channel, error number:0x%x.\n", u16DevId, u8ChnGrpId,
                s32Ret);
    }

    pChnIfStatus->bDisabling = FALSE;
    CamOsRwsemUpWrite(&pChnIfStatus->stChnRwSem);

    return s32Ret;
}

MI_S32 MI_AI_Read(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId, MI_AI_Data_t *pstData, MI_AI_Data_t *pstEchoRefData,
                  MI_S32 s32TimeoutMs)
{
    MI_S32 s32Ret;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE bufHandle;
    MI_SYS_ChnPort_t stChnPort;
    _MI_AI_DevIfStatus_t *pDevIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;
    MI_AI_ChnGrpMuteStatus_t stGetChnGrpMuteStatus;
    MI_AI_ChnGrpBufInfo_t stChnGrpBufInfo;
    _MI_AI_BufInfo_t *pstBufInfoListEntry;
    MI_U32 u32SampleIdx;
    MI_U32 u32SampleCountPerPhyChn;
    MI_U32 u32SizePerPhyChn;
    MI_U8 u8PhyChnIdx;
    MI_U32 u32FormatBytes;
    MI_AI_ChnGrpEnableStatus_t stChnGrpEnableStatus;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);
    if (NULL == pstData && NULL == pstEchoRefData)
    {
        return MI_AI_ERR_NULL_PTR;
    }

    if (s32TimeoutMs < -1)
    {
        DBG_ERR("MI AI device %d ChnGrp %d invalided paramter s32TimeoutMs[%d].\n", u16DevId, u8ChnGrpId, s32TimeoutMs);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    MI_AI_CHECK_INIT();
    pDevIfStatus = &gp_pIfStatus[u16DevId];
    pChnIfStatus = &pDevIfStatus->astChnGroupIfStatus[u8ChnGrpId];

    CamOsMutexLock(&pChnIfStatus->stReadMutex);
    CamOsRwsemDownWrite(&pChnIfStatus->stChnRwSem);

    if (pChnIfStatus->bDisabling)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stChnGrpEnableStatus, 0, sizeof(stChnGrpEnableStatus));
    stChnGrpEnableStatus.u16DevId   = u16DevId;
    stChnGrpEnableStatus.u8ChnGrpId = u8ChnGrpId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_CHN_GRP_ENABLE, &stChnGrpEnableStatus);
    if (MI_SUCCESS != s32Ret)
    {
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == stChnGrpEnableStatus.bChnGrpEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (-1 == pChnIfStatus->s32ChnFd)
    {
        DBG_ERR("Fd of MI AI device %d ChnGrp %d is error.\n", u16DevId, u8ChnGrpId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    stChnPort.eModId    = E_MI_MODULE_ID_AI;
    stChnPort.u32DevId  = AiDevId;
    stChnPort.u32ChnId  = u8ChnGrpId;
    stChnPort.u32PortId = 0;

    memset(&stBufInfo, 0, sizeof(stBufInfo));

    s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &bufHandle);
    if (MI_SUCCESS != s32Ret && 0 != s32TimeoutMs)
    {
        s32Ret = _MI_AI_WaitData(pChnIfStatus, s32TimeoutMs);
        if (MI_SUCCESS != s32Ret)
        {
            goto UNLOCK_AND_RETURN;
        }
        s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &bufHandle);
    }

    if (MI_SUCCESS == s32Ret)
    {
        memset(&stGetChnGrpMuteStatus, 0, sizeof(stGetChnGrpMuteStatus));
        stGetChnGrpMuteStatus.u16DevId   = u16DevId;
        stGetChnGrpMuteStatus.u8ChnGrpId = u8ChnGrpId;
        s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_MUTE, &stGetChnGrpMuteStatus);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("MI AI device %d ChnGrp %d failed to get mute status of channel group.\n", u16DevId, u8ChnGrpId);
        }

        memset(&stChnGrpBufInfo, 0, sizeof(stChnGrpBufInfo));
        stChnGrpBufInfo.u16DevId = u16DevId;
        s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_CHN_GRP_BUF_INFO, &stChnGrpBufInfo);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("MI AI device %d ChnGrp %d failed to get buf info of channel group.\n", u16DevId, u8ChnGrpId);
            MI_SYS_ChnOutputPortPutBuf(bufHandle);
            goto UNLOCK_AND_RETURN;
        }

        pstBufInfoListEntry = (_MI_AI_BufInfo_t *)CamOsMemAlloc(sizeof(_MI_AI_BufInfo_t));
        if (NULL == pstBufInfoListEntry)
        {
            MI_SYS_ChnOutputPortPutBuf(bufHandle);
            s32Ret = MI_AI_ERR_NOBUF;
            goto UNLOCK_AND_RETURN;
        }
        memset(pstBufInfoListEntry, 0, sizeof(_MI_AI_BufInfo_t));
        pstBufInfoListEntry->u64BufSeq   = stBufInfo.stRawData.u64SeqNum;
        pstBufInfoListEntry->bufHandle   = bufHandle;
        pstBufInfoListEntry->pBufVirAddr = stBufInfo.stRawData.pVirAddr;
        pstBufInfoListEntry->u32BufSize  = stBufInfo.stRawData.u32BufSize;
        CAM_OS_LIST_ADD_TAIL(&pstBufInfoListEntry->bufListEntry, &pChnIfStatus->stBufList);

        if (pChnIfStatus->u64RecordSeq != stBufInfo.stRawData.u64SeqNum)
        {
            DBG_WRN("MI AI device %d ChnGrp %d Buffer(s) is lost due to slow fetching.\n", u16DevId, u8ChnGrpId);
            DBG_WRN("Current buf index[%lld], recording buf index[%lld].\n", stBufInfo.stRawData.u64SeqNum,
                    pChnIfStatus->u64RecordSeq);
            pChnIfStatus->u64RecordSeq = stBufInfo.stRawData.u64SeqNum;
        }

        u32FormatBytes          = _MI_AI_Foramt2Bytes(stChnGrpBufInfo.enFormat);
        u32SizePerPhyChn        = stBufInfo.stRawData.u32ContentSize / stChnGrpBufInfo.u8TotalChnCntOfBuf;
        u32SampleCountPerPhyChn = u32SizePerPhyChn / u32FormatBytes;

        if (NULL != pstData)
        {
            memset(pstData, 0, sizeof(MI_AI_Data_t));
            pstData->u64Seq = pChnIfStatus->u64RecordSeq;
            pstData->u64Pts = stBufInfo.u64Pts;

            if (0 != stChnGrpBufInfo.u8IfChnCntOfBuf)
            {
                if (stChnGrpBufInfo.bInterleaved)
                {
                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stGetChnGrpMuteStatus.u8MuteSize; u8PhyChnIdx++)
                    {
                        if (TRUE == stGetChnGrpMuteStatus.abMutes[u8PhyChnIdx])
                        {
                            for (u32SampleIdx = 0; u32SampleIdx < u32SampleCountPerPhyChn; u32SampleIdx++)
                            {
                                memset((MI_U8 *)stBufInfo.stRawData.pVirAddr
                                           + (u32SampleIdx * stChnGrpBufInfo.u8IfChnCntOfBuf + u8PhyChnIdx)
                                                 * u32FormatBytes,
                                       0, u32FormatBytes);
                            }
                        }
                    }

                    pstData->apvBuffer[0] = stBufInfo.stRawData.pVirAddr;
                    pstData->u32Byte[0]   = u32SizePerPhyChn * stChnGrpBufInfo.u8IfChnCntOfBuf;

                    if (NULL != pChnIfStatus->pMicDumpOutPutFile[0])
                    {
                        fwrite(pstData->apvBuffer[0], pstData->u32Byte[0], 1, pChnIfStatus->pMicDumpOutPutFile[0]);
                    }

                    MI_S16 *ps16SrcBuf;
                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8IfChnCntOfBuf; u8PhyChnIdx++)
                    {
                        if (NULL != pChnIfStatus->pMicDumpFile[u8PhyChnIdx])
                        {
                            for (u32SampleIdx = 0; u32SampleIdx < u32SampleCountPerPhyChn; u32SampleIdx++)
                            {
                                ps16SrcBuf = (MI_S16 *)pstData->apvBuffer[0];
                                fwrite((MI_U8 *)ps16SrcBuf
                                           + (u32SampleIdx * stChnGrpBufInfo.u8IfChnCntOfBuf + u8PhyChnIdx)
                                                 * u32FormatBytes,
                                       u32FormatBytes, 1, pChnIfStatus->pMicDumpFile[u8PhyChnIdx]);
                            }
                        }
                    }
                }
                else
                {
                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stGetChnGrpMuteStatus.u8MuteSize; u8PhyChnIdx++)
                    {
                        if (TRUE == stGetChnGrpMuteStatus.abMutes[u8PhyChnIdx])
                        {
                            memset((MI_U8 *)stBufInfo.stRawData.pVirAddr + u32SizePerPhyChn * u8PhyChnIdx, 0,
                                   u32SizePerPhyChn);
                        }
                    }

                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8IfChnCntOfBuf; u8PhyChnIdx++)
                    {
                        pstData->apvBuffer[u8PhyChnIdx] =
                            (MI_U8 *)stBufInfo.stRawData.pVirAddr + u32SizePerPhyChn * u8PhyChnIdx;
                        pstData->u32Byte[u8PhyChnIdx] = u32SizePerPhyChn;

                        if (NULL != pChnIfStatus->pMicDumpOutPutFile[u8PhyChnIdx])
                        {
                            fwrite(pstData->apvBuffer[u8PhyChnIdx], pstData->u32Byte[u8PhyChnIdx], 1,
                                   pChnIfStatus->pMicDumpOutPutFile[u8PhyChnIdx]);
                        }
                    }

                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8IfChnCntOfBuf; u8PhyChnIdx++)
                    {
                        if (NULL != pChnIfStatus->pMicDumpFile[u8PhyChnIdx])
                        {
                            fwrite(pstData->apvBuffer[u8PhyChnIdx], pstData->u32Byte[u8PhyChnIdx], 1,
                                   pChnIfStatus->pMicDumpFile[u8PhyChnIdx]);
                        }
                    }
                }
            }
        }

        if (NULL != pstEchoRefData)
        {
            memset(pstEchoRefData, 0, sizeof(MI_AI_Data_t));
            pstEchoRefData->u64Seq = pChnIfStatus->u64RecordSeq;
            pstEchoRefData->u64Pts = stBufInfo.u64Pts;

            if (0 != stChnGrpBufInfo.u8EchoChnCntOfBuf)
            {
                if (stChnGrpBufInfo.bInterleaved)
                {
                    if (stChnGrpBufInfo.u8EchoChnCntOfBuf == stChnGrpBufInfo.u8TotalChnCntOfBuf)
                    {
                        pstEchoRefData->apvBuffer[0] = stBufInfo.stRawData.pVirAddr;
                        pstEchoRefData->u32Byte[0]   = u32SizePerPhyChn * stChnGrpBufInfo.u8EchoChnCntOfBuf;
                    }
                    else if (stChnGrpBufInfo.u8EchoChnCntOfBuf < stChnGrpBufInfo.u8TotalChnCntOfBuf)
                    {
                        pstEchoRefData->apvBuffer[0] = (MI_U8 *)stBufInfo.stRawData.pVirAddr
                                                       + u32SizePerPhyChn * stChnGrpBufInfo.u8IfChnCntOfBuf;
                        pstEchoRefData->u32Byte[0] = u32SizePerPhyChn * stChnGrpBufInfo.u8EchoChnCntOfBuf;
                    }

                    if (NULL != pChnIfStatus->pEchoDumpOutPutFile[0])
                    {
                        fwrite(pstEchoRefData->apvBuffer[0], pstEchoRefData->u32Byte[0], 1,
                               pChnIfStatus->pEchoDumpOutPutFile[0]);
                    }

                    MI_S16 *ps16SrcBuf;
                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8EchoChnCntOfBuf; u8PhyChnIdx++)
                    {
                        if (NULL != pChnIfStatus->pEchoDumpFile[u8PhyChnIdx])
                        {
                            for (u32SampleIdx = 0; u32SampleIdx < u32SampleCountPerPhyChn; u32SampleIdx++)
                            {
                                ps16SrcBuf = (MI_S16 *)pstEchoRefData->apvBuffer[0];
                                fwrite((MI_U8 *)ps16SrcBuf
                                           + (u32SampleIdx * stChnGrpBufInfo.u8EchoChnCntOfBuf + u8PhyChnIdx)
                                                 * u32FormatBytes,
                                       u32FormatBytes, 1, pChnIfStatus->pEchoDumpFile[u8PhyChnIdx]);
                            }
                        }
                    }
                }
                else
                {
                    if (stChnGrpBufInfo.u8EchoChnCntOfBuf == stChnGrpBufInfo.u8TotalChnCntOfBuf)
                    {
                        for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8EchoChnCntOfBuf; u8PhyChnIdx++)
                        {
                            pstEchoRefData->apvBuffer[u8PhyChnIdx] =
                                (MI_U8 *)stBufInfo.stRawData.pVirAddr + u32SizePerPhyChn * u8PhyChnIdx;
                            pstEchoRefData->u32Byte[u8PhyChnIdx] = u32SizePerPhyChn;

                            if (NULL != pChnIfStatus->pEchoDumpOutPutFile[u8PhyChnIdx])
                            {
                                fwrite(pstEchoRefData->apvBuffer[u8PhyChnIdx], pstEchoRefData->u32Byte[u8PhyChnIdx], 1,
                                       pChnIfStatus->pEchoDumpOutPutFile[u8PhyChnIdx]);
                            }
                        }
                    }
                    else if (stChnGrpBufInfo.u8EchoChnCntOfBuf < stChnGrpBufInfo.u8TotalChnCntOfBuf)
                    {
                        for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8EchoChnCntOfBuf; u8PhyChnIdx++)
                        {
                            pstEchoRefData->apvBuffer[u8PhyChnIdx] =
                                (MI_U8 *)stBufInfo.stRawData.pVirAddr
                                + u32SizePerPhyChn * (stChnGrpBufInfo.u8IfChnCntOfBuf + u8PhyChnIdx);
                            pstEchoRefData->u32Byte[u8PhyChnIdx] = u32SizePerPhyChn;

                            if (NULL != pChnIfStatus->pEchoDumpOutPutFile[u8PhyChnIdx])
                            {
                                fwrite(pstEchoRefData->apvBuffer[u8PhyChnIdx], pstEchoRefData->u32Byte[u8PhyChnIdx], 1,
                                       pChnIfStatus->pEchoDumpOutPutFile[u8PhyChnIdx]);
                            }
                        }
                    }

                    for (u8PhyChnIdx = 0; u8PhyChnIdx < stChnGrpBufInfo.u8EchoChnCntOfBuf; u8PhyChnIdx++)
                    {
                        if (NULL != pChnIfStatus->pEchoDumpFile[u8PhyChnIdx])
                        {
                            fwrite(pstEchoRefData->apvBuffer[u8PhyChnIdx], pstEchoRefData->u32Byte[u8PhyChnIdx], 1,
                                   pChnIfStatus->pEchoDumpFile[u8PhyChnIdx]);
                        }
                    }
                }
            }
        }

        pChnIfStatus->u64RecordSeq++;
    }

UNLOCK_AND_RETURN:
    CamOsRwsemUpWrite(&pChnIfStatus->stChnRwSem);
    CamOsMutexUnlock(&pChnIfStatus->stReadMutex);

    return s32Ret;
}

MI_S32 MI_AI_ReleaseData(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId, MI_AI_Data_t *pstData, MI_AI_Data_t *pstEchoRefData)
{
    MI_S32 s32Ret;
    _MI_AI_DevIfStatus_t *pDevIfStatus;
    _MI_AI_ChnGroupIfStatus_t *pChnIfStatus;
    MI_AI_ChnGrpEnableStatus_t stChnGrpEnableStatus;
    MI_U64 u64BufSeq;
    _MI_AI_BufInfo_t *pRecordBuf;
    _MI_AI_BufInfo_t *pstTmpRecordBuf;
    MI_BOOL bFindBuf = FALSE;
    MI_U16 u16SocId  = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId  = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);
    if (NULL == pstData && NULL == pstEchoRefData)
    {
        return MI_AI_ERR_NULL_PTR;
    }

    MI_AI_CHECK_INIT();
    pDevIfStatus = &gp_pIfStatus[u16DevId];
    pChnIfStatus = &pDevIfStatus->astChnGroupIfStatus[u8ChnGrpId];

    CamOsRwsemDownWrite(&pChnIfStatus->stChnRwSem);

    memset(&stChnGrpEnableStatus, 0, sizeof(stChnGrpEnableStatus));
    stChnGrpEnableStatus.u16DevId   = u16DevId;
    stChnGrpEnableStatus.u8ChnGrpId = u8ChnGrpId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_CHN_GRP_ENABLE, &stChnGrpEnableStatus);
    if (MI_SUCCESS != s32Ret)
    {
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == stChnGrpEnableStatus.bChnGrpEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (NULL != pstData && NULL == pstEchoRefData)
    {
        u64BufSeq = pstData->u64Seq;
    }
    else if (NULL == pstData && NULL != pstEchoRefData)
    {
        u64BufSeq = pstEchoRefData->u64Seq;
    }
    else
    {
        if (pstData->u64Seq != pstEchoRefData->u64Seq)
        {
            DBG_WRN("MI AI device %d ChnGrp %d, seq num of pstData is not equal to the seq num of pstEchoRefData.\n",
                    u16DevId, u8ChnGrpId);
        }
        u64BufSeq = pstData->u64Seq;
    }

    if (!CAM_OS_LIST_EMPTY_CAREFUL(&pChnIfStatus->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pRecordBuf, pstTmpRecordBuf, &pChnIfStatus->stBufList, bufListEntry)
        {
            if (pRecordBuf->u64BufSeq == u64BufSeq)
            {
                bFindBuf = TRUE;
                break;
            }
        }

        if (bFindBuf)
        {
            MI_SYS_FlushInvCache(pRecordBuf->pBufVirAddr, pRecordBuf->u32BufSize);
            MI_SYS_ChnOutputPortPutBuf(pRecordBuf->bufHandle);
            CAM_OS_LIST_DEL(&pRecordBuf->bufListEntry);
            CamOsMemRelease(pRecordBuf);
        }
        else
        {
            DBG_WRN("MI AI device %d ChnGrp %d,this Buffer is not in list.", u16DevId, u8ChnGrpId);
        }
    }
    else
    {
        DBG_WRN("MI AI device %d ChnGrp %d,this Buffer is not in list.", u16DevId, u8ChnGrpId);
    }

UNLOCK_AND_RETURN:
    CamOsRwsemUpWrite(&pChnIfStatus->stChnRwSem);

    return s32Ret;
}

MI_S32 MI_AI_SetGain(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId, const MI_S16 as16Gains[], MI_U8 u8GainSize)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpDpgaGain_t stDpgaGain;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_CHNGRPID_OR_ECHO(u16SocId, u16DevId, u8ChnGrpId);
    MI_AI_CHECK_POINTER(as16Gains);

    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }

    if (u8GainSize > MI_AI_MAX_CHN_NUM)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    memset(&stDpgaGain, 0, sizeof(stDpgaGain));
    stDpgaGain.u16DevId   = u16DevId;
    stDpgaGain.u8ChnGrpId = u8ChnGrpId;
    stDpgaGain.u8GainSize = u8GainSize;
    memcpy(stDpgaGain.as16DpgaGains, as16Gains, sizeof(MI_S16) * u8GainSize);

    s32Ret = MI_SYSCALL(u16SocId, MI_AI_SET_DPGA_GAIN, &stDpgaGain);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI device %d ChnGrp %d failed to set dpga gain, error number:0x%x.\n", u16DevId, u8ChnGrpId,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetGain(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId, MI_S16 as16Gains[], MI_U8 *pu8GainSize)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpDpgaGain_t stDpgaGain;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_CHNGRPID_OR_ECHO(u16SocId, u16DevId, u8ChnGrpId);
    MI_AI_CHECK_POINTER(as16Gains);
    MI_AI_CHECK_POINTER(pu8GainSize);

    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }

    memset(&stDpgaGain, 0, sizeof(stDpgaGain));
    stDpgaGain.u16DevId   = u16DevId;
    stDpgaGain.u8ChnGrpId = u8ChnGrpId;

    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_DPGA_GAIN, &stDpgaGain);
    if (MI_SUCCESS == s32Ret)
    {
        *pu8GainSize = stDpgaGain.u8GainSize;
        memcpy(as16Gains, stDpgaGain.as16DpgaGains, sizeof(MI_S16) * stDpgaGain.u8GainSize);
    }
    else
    {
        DBG_ERR("MI AI device %d Chn%d failed to get dpga gain, error number:0x%x.\n", u16DevId, u8ChnGrpId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId, const MI_BOOL abMutes[], MI_U8 u8MuteSize)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpMuteStatus_t stMuteStatus;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);
    MI_AI_CHECK_POINTER(abMutes);

    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }

    if (u8MuteSize > MI_AI_MAX_CHN_NUM)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    memset(&stMuteStatus, 0, sizeof(stMuteStatus));
    stMuteStatus.u16DevId   = u16DevId;
    stMuteStatus.u8ChnGrpId = u8ChnGrpId;
    stMuteStatus.u8MuteSize = u8MuteSize;
    memcpy(stMuteStatus.abMutes, abMutes, sizeof(MI_BOOL) * u8MuteSize);

    s32Ret = MI_SYSCALL(u16SocId, MI_AI_SET_MUTE, &stMuteStatus);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI device %d ChnGrp %d failed to set mute status, error number:0x%x.\n", u16DevId, u8ChnGrpId,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_U8 u8ChnGrpId, MI_BOOL abMutes[], MI_U8 *pu8MuteSize)
{
    MI_S32 s32Ret;
    MI_AI_ChnGrpMuteStatus_t stMuteStatus;
    MI_U16 u16SocId = MI_AI_SOC_ID(AiDevId);
    MI_U16 u16DevId = MI_AI_DEV_ID(AiDevId);

    _MI_AI_InitGlobalData();

    MI_AI_CHECK_DEVID(u16DevId);
    MI_AI_CHECK_CHNGRPID(u16SocId, u16DevId, u8ChnGrpId);
    MI_AI_CHECK_POINTER(abMutes);
    MI_AI_CHECK_POINTER(pu8MuteSize);

    if (MI_AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AI_ERR_NOT_PERM;
    }

    memset(&stMuteStatus, 0, sizeof(stMuteStatus));
    stMuteStatus.u16DevId   = u16DevId;
    stMuteStatus.u8ChnGrpId = u8ChnGrpId;

    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_MUTE, &stMuteStatus);
    if (MI_SUCCESS == s32Ret)
    {
        *pu8MuteSize = stMuteStatus.u8MuteSize;
        memcpy(abMutes, stMuteStatus.abMutes, sizeof(MI_BOOL) * stMuteStatus.u8MuteSize);
    }
    else
    {
        DBG_ERR("MI AI device %d Chn%d failed to get mute status, error number:0x%x.\n", u16DevId, u8ChnGrpId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_SetIfGain(MI_AI_If_e enAiIf, MI_S16 s16LeftGain, MI_S16 s16RightGain)
{
    MI_S32 s32Ret;
    MI_AI_IfGain_t stIfGain;
    MI_U16 u16SocId = 0;

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_IF(enAiIf);

    memset(&stIfGain, 0, sizeof(stIfGain));
    stIfGain.enAiIf      = enAiIf;
    stIfGain.s16LeftGain  = s16LeftGain;
    stIfGain.s16RightGain = s16RightGain;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_SET_IF_GAIN, &stIfGain);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI failed to set if gain, error number:0x%x.\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetIfGain(MI_AI_If_e enAiIf, MI_S16 *ps16LeftIfGain, MI_S16 *ps16RightIfGain)
{
    MI_S32 s32Ret;
    MI_AI_IfGain_t stIfGain;
    MI_U16 u16SocId = 0;

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_IF(enAiIf);
    MI_AI_CHECK_POINTER(ps16LeftIfGain);
    MI_AI_CHECK_POINTER(ps16RightIfGain);

    memset(&stIfGain, 0, sizeof(stIfGain));
    stIfGain.enAiIf = enAiIf;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_IF_GAIN, &stIfGain);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI failed to get if gain, error number:0x%x.\n", s32Ret);
    }
    else
    {
        *ps16LeftIfGain  = stIfGain.s16LeftGain;
        *ps16RightIfGain = stIfGain.s16RightGain;
    }

    return s32Ret;
}

MI_S32 MI_AI_SetI2SConfig(MI_AI_If_e enAiI2SIf, const MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32Ret;
    MI_AI_I2sConfig_t stI2sConfig;
    MI_U16 u16SocId = 0;

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_IF(enAiI2SIf);
    MI_AI_CHECK_POINTER(pstConfig);

    stI2sConfig.enAiI2SIf = enAiI2SIf;
    stI2sConfig.stConfig  = *pstConfig;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_SET_I2S_CONFIG, &stI2sConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI failed to set i2s config, error number:0x%x.\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetI2SConfig(MI_AI_If_e enAiI2SIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32Ret;
    MI_AI_I2sConfig_t stI2sConfig;
    MI_U16 u16SocId = 0;

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_IF(enAiI2SIf);
    MI_AI_CHECK_POINTER(pstConfig);

    memset(&stI2sConfig, 0, sizeof(stI2sConfig));
    stI2sConfig.enAiI2SIf = enAiI2SIf;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_I2S_CONFIG, &stI2sConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AI failed to get i2s config, error number:0x%x.\n", s32Ret);
    }
    else
    {
        *pstConfig = stI2sConfig.stConfig;
    }

    return s32Ret;
}

MI_S32 MI_AI_SetIfMute(MI_AI_If_e enAiIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MI_S32 s32Ret;
    MI_AI_IfMute_t stIfMute;
    MI_U16 u16SocId = 0;

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_IF(enAiIf);

    memset(&stIfMute, 0, sizeof(stIfMute));
    stIfMute.enAiIf     = enAiIf;
    stIfMute.bLeftMute  = bLeftMute;
    stIfMute.bRightMute = bRightMute;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_SET_IF_MUTE, &stIfMute);

    return s32Ret;
}

MI_S32 MI_AI_GetIfMute(MI_AI_If_e enAiIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    MI_S32 s32Ret;
    MI_AI_IfMute_t stIfMute;
    MI_U16 u16SocId = 0;

    _MI_AI_InitGlobalData();
    MI_AI_CHECK_IF(enAiIf);
    MI_AI_CHECK_POINTER(pbLeftMute);
    MI_AI_CHECK_POINTER(pbRightMute);

    memset(&stIfMute, 0, sizeof(stIfMute));
    stIfMute.enAiIf = enAiIf;
    s32Ret = MI_SYSCALL(u16SocId, MI_AI_GET_IF_MUTE, &stIfMute);
    if (MI_SUCCESS == s32Ret)
    {
        *pbLeftMute  = stIfMute.bLeftMute;
        *pbRightMute = stIfMute.bRightMute;
    }
    else
    {
        DBG_ERR("MI AI failed to get if mute, error number:0x%x.\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_InitDev(MI_AI_InitParam_t *pstInitParam)
{
    return MI_SUCCESS;
}

MI_S32 MI_AI_DeInitDev(void)
{
    return MI_SUCCESS;
}
