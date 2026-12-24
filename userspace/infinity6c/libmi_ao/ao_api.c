#define MI_MODULE_NAME "ao"

#include <stdlib.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "ao_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define MI_AO_GET_CHIP_DEV_NUM        _IOWR('i', 0, MI_U8)
#define MI_AO_GET_DEV_ATTR            _IOWR('i', 1, MI_AO_OpenAttr_t)
#define MI_AO_OPEN                    _IOW('i', 2, MI_AO_OpenAttr_t)
#define MI_AO_CLOSE                   _IOW('i', 3, MI_U16)
#define MI_AO_ATTACH_IF               _IOW('i', 4, MI_AO_AttachIfAttr_t)
#define MI_AO_DETACH_IF               _IOW('i', 5, MI_AO_DetachIfAttr_t)
#define MI_AO_SET_CHANNEL_MODE        _IOW('i', 6, MI_AO_SetChannelModeAttr_t)
#define MI_AO_QUERY_DMA_BUFFER_STATUS _IOWR('i', 7, MI_AO_DmaBufferStatus_t)
#define MI_AO_GET_DEV_BUF             _IOWR('i', 8, MI_AO_DevBuf_t)
#define MI_AO_WRITE                   _IOW('i', 9, MI_AO_Write_t)
#define MI_AO_START                   _IOW('i', 10, MI_U16)
#define MI_AO_STOP                    _IOW('i', 11, MI_U16)
#define MI_AO_PAUSE                   _IOW('i', 12, MI_U16)
#define MI_AO_RESUME                  _IOW('i', 13, MI_U16)
#define MI_AO_SET_VOLUME              _IOW('i', 14, MI_AO_Volume_t)
#define MI_AO_GET_VOLUME              _IOWR('i', 15, MI_AO_Volume_t)
#define MI_AO_SET_MUTE                _IOW('i', 16, MI_AO_Mute_t)
#define MI_AO_GET_MUTE                _IOWR('i', 17, MI_AO_Mute_t)
#define MI_AO_SET_IF_MUTE             _IOW('i', 18, MI_AO_IfMute_t)
#define MI_AO_GET_IF_MUTE             _IOWR('i', 19, MI_AO_IfMute_t)
#define MI_AO_SET_I2S_CONFIG          _IOW('i', 20, MI_AO_I2sConfig_t)
#define MI_AO_GET_I2S_CONFIG          _IOWR('i', 21, MI_AO_I2sConfig_t)

#define MI_AO_SOC_ID(AoDevId) ((MI_U32)(AoDevId) >> 16)
#define MI_AO_DEV_ID(AoDevId) ((AoDevId) & 0xFF)

#define MI_AO_IS_PASSTHROUGH_DEV(u16DevId) \
    ((u16DevId) == MI_AUDIO_PASSTHROUGH_DEV_1 || (u16DevId) == MI_AUDIO_PASSTHROUGH_DEV_2)

#define MI_AO_CHECK_DEVID(u16DevId)                                                                              \
    do                                                                                                           \
    {                                                                                                            \
        MI_U8 __u8DevNum__ = _MI_AO_GetDevNumOfChip();                                                           \
        if ((u16DevId) >= __u8DevNum__ && !MI_AO_IS_PASSTHROUGH_DEV(u16DevId))                                   \
        {                                                                                                        \
            DBG_ERR("[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, __LINE__, u16DevId,  \
                    __u8DevNum__ - 1);                                                                           \
            return MI_AO_ERR_INVALID_DEVID;                                                                      \
        }                                                                                                        \
    } while (0)

#define MI_AO_CHECK_POINTER(ptr)                                   \
    do                                                             \
    {                                                              \
        if (NULL == (ptr))                                         \
        {                                                          \
            DBG_ERR("[%s:%d] null pointer.\n", __func__, __LINE__); \
            return MI_AO_ERR_NULL_PTR;                             \
        }                                                          \
    } while (0)

#define MI_AO_CHECK_INIT()                 \
    do                                     \
    {                                      \
        if (NULL == gp_pIfStatus)          \
        {                                  \
            return MI_AO_ERR_SYS_NOTREADY; \
        }                                  \
    } while (0)

#define MI_AO_CHECK_IF(enAoIf)                                                                                \
    do                                                                                                        \
    {                                                                                                         \
        if ((enAoIf) == E_MI_AO_IF_NONE                                                                       \
            || ((enAoIf) != E_MI_AO_IF_DAC_AB && (enAoIf) != E_MI_AO_IF_DAC_CD && (enAoIf) != E_MI_AO_IF_I2S_A \
                && (enAoIf) != E_MI_AO_IF_I2S_B && (enAoIf) != E_MI_AO_IF_ECHO_A                              \
                && (enAoIf) != E_MI_AO_IF_HDMI_A))                                                            \
        {                                                                                                     \
            DBG_ERR("[%s:%d] invalid interface[%d].\n", __func__, __LINE__, enAoIf);                          \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                   \
        }                                                                                                     \
    } while (0)

typedef struct
{
    CamOsRwsem_t stDevRwSem;
    CamOsMutex_t stWriteMutex;
    CamOsMutex_t stTurnMutex;
    void *pDevBuf;
    MI_U32 u32DevBufSize;
    FILE *pDumpFile;
} _MI_AO_DevIfStatus_t;

MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_GetCurPts(MI_U16 u16SocId, MI_U64 *pu64Pts);
void CamOsUsSleep(unsigned int nUsec);

static _MI_AO_DevIfStatus_t *gp_pIfStatus = NULL;

MI_MODULE_DEFINE()

static MI_U32 _MI_AO_FormatToBytes(MI_AUDIO_Format_e enFormat)
{
    MI_U32 u32Bytes = 0;

    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
        {
            u32Bytes = 2;
            break;
        }

        default:
        {
            u32Bytes = 0;
            break;
        }
    }

    return u32Bytes;
}

static MI_U8 _MI_AO_GetDevNumOfChip(void)
{
    static MI_U8 s_u8ChipDevNum = 0;
    MI_S32 s32Ret;
    MI_U16 u16SocId = 0;

    if (0 == s_u8ChipDevNum)
    {
        s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_CHIP_DEV_NUM, &s_u8ChipDevNum);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("Can not get AO dev num of this chip!!!\n");
        }
    }

    return s_u8ChipDevNum;
}

static MI_S32 _MI_AO_InitGlobalData(void)
{
    MI_U32 u32DevIdx;
    MI_U32 u32DeviceNum;
    _MI_AO_DevIfStatus_t *pIfStatus;

    if (NULL == gp_pIfStatus)
    {
        u32DeviceNum = _MI_AO_GetDevNumOfChip();
        if (0 == u32DeviceNum)
        {
            return MI_AO_ERR_SYS_NOTREADY;
        }

        pIfStatus = (_MI_AO_DevIfStatus_t *)CamOsMemAlloc(sizeof(_MI_AO_DevIfStatus_t) * u32DeviceNum);
        if (NULL == pIfStatus)
        {
            DBG_ERR("Failed to alloc memory for AO global interface data.\n");
            return MI_AO_ERR_NOMEM;
        }

        memset(pIfStatus, 0, sizeof(_MI_AO_DevIfStatus_t) * u32DeviceNum);

        for (u32DevIdx = 0; u32DevIdx < u32DeviceNum; u32DevIdx++)
        {
            CamOsRwsemInit(&pIfStatus[u32DevIdx].stDevRwSem);
            CamOsMutexInit(&pIfStatus[u32DevIdx].stWriteMutex);
            CamOsMutexInit(&pIfStatus[u32DevIdx].stTurnMutex);
        }

        if (!__sync_bool_compare_and_swap(&gp_pIfStatus, NULL, pIfStatus))
        {
            CamOsMemRelease(pIfStatus);
        }
    }

    return MI_SUCCESS;
}

static void _MI_AO_LockDev(_MI_AO_DevIfStatus_t *pDevIfStatus)
{
    CamOsMutexLock(&pDevIfStatus->stTurnMutex);
    CamOsRwsemDownWrite(&pDevIfStatus->stDevRwSem);
    CamOsMutexUnlock(&pDevIfStatus->stTurnMutex);
}

static MI_S32 _MI_AO_OpenDumpFile(MI_U16 u16SocId, MI_U16 u16DevId)
{
    MI_S32 s32Ret;
    char *pEnvValue = NULL;
    char tmpDumpFileName[512];
    char soundModeStr[128];
    _MI_AO_DevIfStatus_t *pDevIfStatus;
    MI_AO_OpenAttr_t stGetDevAttr;

    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_INIT();

    pDevIfStatus = &gp_pIfStatus[u16DevId];

    pEnvValue = getenv("MI_AO_DUMP_PCM_ENABLE");
    if ((NULL != pEnvValue) && (0 != pEnvValue[0]) && (1 == atoi(pEnvValue)))
    {
        pEnvValue = getenv("MI_AO_DUMP_PATH");
        if ((NULL != pEnvValue) && (0 != pEnvValue[0]))
        {
            memset(soundModeStr, 0, sizeof(soundModeStr));
            memset(&stGetDevAttr, 0, sizeof(stGetDevAttr));
            stGetDevAttr.u16DevId = u16DevId;
            s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_DEV_ATTR, &stGetDevAttr);
            (void)s32Ret;

            switch (stGetDevAttr.stAttr.enSoundMode)
            {
                case E_MI_AUDIO_SOUND_MODE_MONO:
                {
                    strcpy(soundModeStr, "Mono");
                    break;
                }

                case E_MI_AUDIO_SOUND_MODE_STEREO:
                {
                    strcpy(soundModeStr, "Stereo");
                    break;
                }

                default:
                {
                    strcpy(soundModeStr, "Unknown");
                    break;
                }
            }

            memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
            snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AO_Dev%d_%d_%s.pcm", pEnvValue, u16DevId,
                     stGetDevAttr.stAttr.enSampleRate, soundModeStr);
            pDevIfStatus->pDumpFile = fopen(tmpDumpFileName, "w+");
            if (NULL == pDevIfStatus->pDumpFile)
            {
                DBG_ERR("MI AO device %d failed to open dump pcm file.\n", u16DevId);
            }
            else
            {
                DBG_ERR("MI AO device %d open dump pcm file successfully.\n", u16DevId);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AO_CloseDumpFile(MI_U16 u16SocId, MI_U16 u16DevId)
{
    _MI_AO_DevIfStatus_t *pDevIfStatus;

    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_INIT();

    pDevIfStatus = &gp_pIfStatus[u16DevId];

    if (NULL != pDevIfStatus->pDumpFile)
    {
        fclose(pDevIfStatus->pDumpFile);
        pDevIfStatus->pDumpFile = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_AO_Open(MI_AUDIO_DEV AoDevId, const MI_AO_Attr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_AO_OpenAttr_t stOpenAttr;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_POINTER(pstAttr);

    memset(&stOpenAttr, 0, sizeof(stOpenAttr));
    stOpenAttr.u16DevId = u16DevId;
    stOpenAttr.stAttr   = *pstAttr;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_OPEN, &stOpenAttr);
    if (MI_SUCCESS == s32Ret && !MI_AO_IS_PASSTHROUGH_DEV(u16DevId) && NULL != gp_pIfStatus)
    {
        _MI_AO_LockDev(&gp_pIfStatus[u16DevId]);
        if (NULL == gp_pIfStatus[u16DevId].pDumpFile)
        {
            _MI_AO_OpenDumpFile(u16SocId, u16DevId);
        }
        CamOsRwsemUpWrite(&gp_pIfStatus[u16DevId].stDevRwSem);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetAttr(MI_AUDIO_DEV AoDevId, MI_AO_Attr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_AO_OpenAttr_t stDevAttr;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_POINTER(pstAttr);

    memset(&stDevAttr, 0, sizeof(stDevAttr));
    stDevAttr.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_DEV_ATTR, &stDevAttr);
    if (MI_SUCCESS == s32Ret)
    {
        *pstAttr = stDevAttr.stAttr;
    }

    return s32Ret;
}

MI_S32 MI_AO_Close(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret;
    _MI_AO_DevIfStatus_t *pDevIfStatus;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    if (MI_AO_IS_PASSTHROUGH_DEV(u16DevId) || NULL == gp_pIfStatus)
    {
        return MI_SYSCALL(u16SocId, MI_AO_CLOSE, &u16DevId);
    }

    pDevIfStatus = &gp_pIfStatus[u16DevId];

    _MI_AO_LockDev(pDevIfStatus);

    if (NULL != pDevIfStatus->pDevBuf && 0 != pDevIfStatus->u32DevBufSize)
    {
        MI_SYS_Munmap(pDevIfStatus->pDevBuf, pDevIfStatus->u32DevBufSize);
        pDevIfStatus->pDevBuf       = NULL;
        pDevIfStatus->u32DevBufSize = 0;
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_AO_CLOSE, &u16DevId);
    if (MI_SUCCESS == s32Ret)
    {
        _MI_AO_CloseDumpFile(u16SocId, u16DevId);
    }

    CamOsRwsemUpWrite(&pDevIfStatus->stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_AttachIf(MI_AUDIO_DEV AoDevId, MI_AO_If_e enAoIfs, MI_U32 u32AudioDelay)
{
    MI_S32 s32Ret;
    MI_AO_AttachIfAttr_t stAttachIfAttr;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    memset(&stAttachIfAttr, 0, sizeof(stAttachIfAttr));
    stAttachIfAttr.u16DevId      = u16DevId;
    stAttachIfAttr.enAoIfs       = enAoIfs;
    stAttachIfAttr.u32AudioDelay = u32AudioDelay;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_ATTACH_IF, &stAttachIfAttr);

    return s32Ret;
}

MI_S32 MI_AO_DetachIf(MI_AUDIO_DEV AoDevId, MI_AO_If_e enAoIfs)
{
    MI_S32 s32Ret;
    MI_AO_DetachIfAttr_t stDetachIfAttr;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    memset(&stDetachIfAttr, 0, sizeof(stDetachIfAttr));
    stDetachIfAttr.u16DevId = u16DevId;
    stDetachIfAttr.enAoIfs  = enAoIfs;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_DETACH_IF, &stDetachIfAttr);

    return s32Ret;
}

MI_S32 MI_AO_SetChannelMode(MI_AUDIO_DEV AoDevId, MI_AO_ChannelMode_e enChannelMode)
{
    MI_S32 s32Ret;
    MI_AO_SetChannelModeAttr_t stSetChannelModeAttr;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    memset(&stSetChannelModeAttr, 0, sizeof(stSetChannelModeAttr));
    stSetChannelModeAttr.u16DevId      = u16DevId;
    stSetChannelModeAttr.enChannelMode = enChannelMode;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_SET_CHANNEL_MODE, &stSetChannelModeAttr);

    return s32Ret;
}

MI_S32 MI_AO_OpenWithCfgFile(MI_AUDIO_DEV AoDevId, const char *pCfgPath)
{
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_QueryDmaBufferStatus(MI_U16 u16SocId, MI_U16 u16DevId, MI_U32 *pu32DmaBufferSize,
                                                 MI_U32 *pu32CurrentLen)
{
    MI_S32 s32Ret;
    MI_AO_DmaBufferStatus_t stDmaBufferStatus;

    MI_AO_CHECK_DEVID(u16DevId);

    memset(&stDmaBufferStatus, 0, sizeof(stDmaBufferStatus));
    stDmaBufferStatus.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_QUERY_DMA_BUFFER_STATUS, &stDmaBufferStatus);
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    *pu32DmaBufferSize = stDmaBufferStatus.u32DmaBufferSize;
    *pu32CurrentLen    = stDmaBufferStatus.u32CurrentLen;

    return s32Ret;
}

static MI_S32 _MI_AO_MapDevBuf(_MI_AO_DevIfStatus_t *pDevIfStatus, MI_U16 u16SocId, MI_U16 u16DevId)
{
    MI_S32 s32Ret;
    MI_AO_DevBuf_t stDevBuf;

    if (NULL == pDevIfStatus->pDevBuf || 0 == pDevIfStatus->u32DevBufSize)
    {
        memset(&stDevBuf, 0, sizeof(stDevBuf));
        stDevBuf.u16DevId = u16DevId;
        s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_DEV_BUF, &stDevBuf);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("MI AO device %d failed to get device buf.\n", u16DevId);
            return s32Ret;
        }

        if (0 == stDevBuf.u64DevBufPhyAddr || 0 == stDevBuf.u32BufferSize)
        {
            DBG_ERR("MI AO device %d has not been opened.\n", u16DevId);
            return MI_AO_ERR_NOT_INIT;
        }

        s32Ret = MI_SYS_Mmap(stDevBuf.u64DevBufPhyAddr, stDevBuf.u32BufferSize, &pDevIfStatus->pDevBuf, FALSE);
        if (MI_SUCCESS != s32Ret || NULL == pDevIfStatus->pDevBuf)
        {
            DBG_ERR("MI AO device %d failed to mmap memory.\n", u16DevId);
            pDevIfStatus->pDevBuf = NULL;
            return MI_AO_ERR_NOVASPACE;
        }

        pDevIfStatus->u32DevBufSize = stDevBuf.u32BufferSize;
    }

    return MI_SUCCESS;
}

MI_S32 MI_AO_Write(MI_AUDIO_DEV AoDevId, const void *pvBuffer, MI_U32 u32Byte, MI_U64 u64Pts, MI_S32 s32TimeoutMs)
{
    MI_S32 s32Ret;
    _MI_AO_DevIfStatus_t *pDevIfStatus;
    MI_AO_Write_t stAoWrite;
    MI_S32 s32CheckTimes   = 0;
    MI_BOOL bBlockEndless  = FALSE;
    MI_U32 u32RetryInterval;
    MI_U32 u32FrameBytes;
    MI_AO_OpenAttr_t stGetDevAttr;
    MI_U32 u32DmaBufferSize;
    MI_U32 u32CurrentLen;
    MI_BOOL bHaveEnoughBufSize = FALSE;
    MI_U16 u16SocId            = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId            = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_POINTER(pvBuffer);

    if (0 == u32Byte)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (s32TimeoutMs < -1)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (MI_AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    MI_AO_CHECK_INIT();

    pDevIfStatus = &gp_pIfStatus[u16DevId];

    CamOsMutexLock(&pDevIfStatus->stWriteMutex);
    _MI_AO_LockDev(pDevIfStatus);

    s32Ret = _MI_AO_MapDevBuf(pDevIfStatus, u16SocId, u16DevId);
    if (MI_SUCCESS != s32Ret)
    {
        goto UNLOCK_AND_RETURN;
    }

    if (u32Byte > pDevIfStatus->u32DevBufSize)
    {
        DBG_ERR("MI AO device %d, input buffer size[%u] is greater than device buffer size[%d].\n", u16DevId, u32Byte,
                pDevIfStatus->u32DevBufSize);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    stGetDevAttr.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_DEV_ATTR, &stGetDevAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AO device %d failed to get device attr.\n", u16DevId);
        goto UNLOCK_AND_RETURN;
    }

    u32FrameBytes = _MI_AO_FormatToBytes(stGetDevAttr.stAttr.enFormat) * stGetDevAttr.stAttr.enSoundMode;
    if (0 == u32FrameBytes || 0 == stGetDevAttr.stAttr.enSampleRate)
    {
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    u32RetryInterval = u32Byte / u32FrameBytes * 1000 / stGetDevAttr.stAttr.enSampleRate / 4;
    if (0 == u32RetryInterval)
    {
        u32RetryInterval = 1;
    }

    if (-1 == s32TimeoutMs)
    {
        bBlockEndless = TRUE;
    }
    else if (0 != s32TimeoutMs)
    {
        if (s32TimeoutMs < u32RetryInterval)
        {
            s32CheckTimes = 1;
        }
        else
        {
            s32CheckTimes = s32TimeoutMs / u32RetryInterval;
        }
    }

    while (bBlockEndless || s32CheckTimes-- >= 0)
    {
        s32Ret = _MI_AO_QueryDmaBufferStatus(u16SocId, u16DevId, &u32DmaBufferSize, &u32CurrentLen);
        if (MI_SUCCESS != s32Ret)
        {
            goto UNLOCK_AND_RETURN;
        }

        if (u32Byte >= u32DmaBufferSize)
        {
            DBG_ERR("MI AO device %d, send size[%d] is greater/equal than dma buffer size[%d].\n", u16DevId, u32Byte,
                    u32DmaBufferSize);
            s32Ret = MI_AO_ERR_NOBUF;
            goto UNLOCK_AND_RETURN;
        }

        if (u32DmaBufferSize - u32CurrentLen >= u32Byte)
        {
            bHaveEnoughBufSize = TRUE;
            break;
        }

        if (bBlockEndless || s32CheckTimes >= 0)
        {
            CamOsRwsemUpWrite(&pDevIfStatus->stDevRwSem);
            CamOsUsSleep(u32RetryInterval * 1000);
            _MI_AO_LockDev(pDevIfStatus);

            s32Ret = _MI_AO_MapDevBuf(pDevIfStatus, u16SocId, u16DevId);
            if (MI_SUCCESS != s32Ret)
            {
                goto UNLOCK_AND_RETURN;
            }
            if (u32Byte > pDevIfStatus->u32DevBufSize)
            {
                s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
                goto UNLOCK_AND_RETURN;
            }
        }
    }

    if (FALSE == bHaveEnoughBufSize)
    {
        s32Ret = MI_AO_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }

    memcpy(pDevIfStatus->pDevBuf, pvBuffer, u32Byte);
    MI_SYS_FlushInvCache(pDevIfStatus->pDevBuf, u32Byte);

    stAoWrite.u16DevId = u16DevId;
    stAoWrite.u32Bytes = u32Byte;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_WRITE, &stAoWrite);
    if (MI_SUCCESS == s32Ret)
    {
        if (NULL != pDevIfStatus->pDumpFile)
        {
            fwrite(pDevIfStatus->pDevBuf, u32Byte, 1, pDevIfStatus->pDumpFile);
        }
    }

UNLOCK_AND_RETURN:
    CamOsRwsemUpWrite(&pDevIfStatus->stDevRwSem);
    CamOsMutexUnlock(&pDevIfStatus->stWriteMutex);

    return s32Ret;
}

MI_S32 MI_AO_Start(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    if (MI_AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_AO_START, &u16DevId);

    return s32Ret;
}

MI_S32 MI_AO_Stop(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    if (MI_AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_AO_STOP, &u16DevId);

    return s32Ret;
}

MI_S32 MI_AO_Pause(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    if (MI_AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_AO_PAUSE, &u16DevId);

    return s32Ret;
}

MI_S32 MI_AO_Resume(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    if (MI_AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_AO_RESUME, &u16DevId);

    return s32Ret;
}

MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S8 s8LeftVolume, MI_S8 s8RightVolume, MI_AO_GainFading_e enFading)
{
    MI_S32 s32Ret;
    MI_AO_Volume_t stVolume;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    stVolume.u16DevId      = u16DevId;
    stVolume.s8LeftVolume  = s8LeftVolume;
    stVolume.s8RightVolume = s8RightVolume;
    stVolume.enFading      = enFading;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_SET_VOLUME, &stVolume);

    return s32Ret;
}

MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S8 *ps8LeftVolume, MI_S8 *ps8RightVolume)
{
    MI_S32 s32Ret;
    MI_AO_Volume_t stVolume;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_POINTER(ps8LeftVolume);
    MI_AO_CHECK_POINTER(ps8RightVolume);

    memset(&stVolume, 0, sizeof(stVolume));
    stVolume.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_VOLUME, &stVolume);
    if (MI_SUCCESS == s32Ret)
    {
        *ps8LeftVolume  = stVolume.s8LeftVolume;
        *ps8RightVolume = stVolume.s8RightVolume;
    }

    return s32Ret;
}

MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bLeftMute, MI_BOOL bRightMute, MI_AO_GainFading_e enFading)
{
    MI_S32 s32Ret;
    MI_AO_Mute_t stMute;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);

    stMute.u16DevId   = u16DevId;
    stMute.bLeftMute  = bLeftMute;
    stMute.bRightMute = bRightMute;
    stMute.enFading   = enFading;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_SET_MUTE, &stMute);

    return s32Ret;
}

MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbLefMute, MI_BOOL *pbRightMute)
{
    MI_S32 s32Ret;
    MI_AO_Mute_t stMute;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_POINTER(pbLefMute);
    MI_AO_CHECK_POINTER(pbRightMute);

    memset(&stMute, 0, sizeof(stMute));
    stMute.u16DevId = u16DevId;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_MUTE, &stMute);
    if (MI_SUCCESS == s32Ret)
    {
        *pbLefMute   = stMute.bLeftMute;
        *pbRightMute = stMute.bRightMute;
    }

    return s32Ret;
}

MI_S32 MI_AO_SetIfVolume(MI_AO_If_e enAoIf, MI_S8 s8LeftVolume, MI_S8 s8RightVolume)
{
    return MI_SUCCESS;
}

MI_S32 MI_AO_GetIfVolume(MI_AO_If_e enAoIf, MI_S8 *ps8LeftVolume, MI_S8 *ps8RightVolume)
{
    MI_AO_CHECK_POINTER(ps8LeftVolume);
    MI_AO_CHECK_POINTER(ps8RightVolume);
    *ps8LeftVolume  = 0;
    *ps8RightVolume = 0;

    return MI_SUCCESS;
}

MI_S32 MI_AO_SetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MI_S32 s32Ret;
    MI_AO_IfMute_t stIfMute;
    MI_U16 u16SocId = 0;

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_IF(enAoIf);

    memset(&stIfMute, 0, sizeof(stIfMute));
    stIfMute.enAoIf     = enAoIf;
    stIfMute.bLeftMute  = bLeftMute;
    stIfMute.bRightMute = bRightMute;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_SET_IF_MUTE, &stIfMute);

    return s32Ret;
}

MI_S32 MI_AO_GetIfMute(MI_AO_If_e enAoIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    MI_S32 s32Ret;
    MI_AO_IfMute_t stIfMute;
    MI_U16 u16SocId = 0;

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_IF(enAoIf);
    MI_AO_CHECK_POINTER(pbLeftMute);
    MI_AO_CHECK_POINTER(pbRightMute);

    memset(&stIfMute, 0, sizeof(stIfMute));
    stIfMute.enAoIf = enAoIf;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_IF_MUTE, &stIfMute);
    if (MI_SUCCESS == s32Ret)
    {
        *pbLeftMute  = stIfMute.bLeftMute;
        *pbRightMute = stIfMute.bRightMute;
    }

    return s32Ret;
}

MI_S32 MI_AO_SetI2SConfig(MI_AO_If_e enAoI2sIf, const MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32Ret;
    MI_AO_I2sConfig_t stI2sConfig;
    MI_U16 u16SocId = 0;

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_IF(enAoI2sIf);
    MI_AO_CHECK_POINTER(pstConfig);

    stI2sConfig.enAoI2SIf = enAoI2sIf;
    stI2sConfig.stConfig  = *pstConfig;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_SET_I2S_CONFIG, &stI2sConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AO failed to set i2s config, error number:0x%x.\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetI2SConfig(MI_AO_If_e enAoI2SIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32Ret;
    MI_AO_I2sConfig_t stI2sConfig;
    MI_U16 u16SocId = 0;

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_IF(enAoI2SIf);
    MI_AO_CHECK_POINTER(pstConfig);

    memset(&stI2sConfig, 0, sizeof(stI2sConfig));
    stI2sConfig.enAoI2SIf = enAoI2SIf;
    s32Ret = MI_SYSCALL(u16SocId, MI_AO_GET_I2S_CONFIG, &stI2sConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("MI AO failed to get i2s config, error number:0x%x.\n", s32Ret);
    }
    else
    {
        *pstConfig = stI2sConfig.stConfig;
    }

    return s32Ret;
}

MI_S32 MI_AO_AdjustSpeed(MI_AUDIO_DEV AoDevId, MI_S32 s32Speed)
{
    return MI_SUCCESS;
}

MI_S32 MI_AO_GetTimestamp(MI_AUDIO_DEV AoDevId, MI_U32 *pu32Remaining, MI_U64 *pu64TStamp)
{
    MI_S32 s32Ret;
    MI_U32 u32DmaBufferSize;
    MI_U32 u32CurrentLen;
    MI_U64 u64Pts;
    MI_U16 u16SocId = MI_AO_SOC_ID(AoDevId);
    MI_U16 u16DevId = MI_AO_DEV_ID(AoDevId);

    _MI_AO_InitGlobalData();
    MI_AO_CHECK_DEVID(u16DevId);
    MI_AO_CHECK_POINTER(pu32Remaining);
    MI_AO_CHECK_POINTER(pu64TStamp);

    s32Ret = _MI_AO_QueryDmaBufferStatus(u16SocId, u16DevId, &u32DmaBufferSize, &u32CurrentLen);
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    *pu32Remaining = u32CurrentLen;
    s32Ret         = MI_SYS_GetCurPts(0, &u64Pts);
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    *pu64TStamp = u64Pts;

    return s32Ret;
}

MI_S32 MI_AO_GetLatency(MI_AUDIO_DEV AoDevId, MI_U32 *pu32Latency)
{
    MI_S32 s32Ret;
    MI_U32 u32Remaining;
    MI_U64 u64Pts;
    MI_AO_Attr_t stAttr;

    MI_AO_CHECK_POINTER(pu32Latency);

    s32Ret = MI_AO_GetTimestamp(AoDevId, &u32Remaining, &u64Pts);
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    s32Ret = MI_AO_GetAttr(AoDevId, &stAttr);
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    *pu32Latency = u32Remaining / ((stAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO ? 4 : 2) * stAttr.enSampleRate / 1000);

    return MI_SUCCESS;
}

MI_S32 MI_AO_InitDev(MI_AO_InitParam_t *pstInitParam)
{
    _MI_AO_InitGlobalData();

    if (_MI_WRAPPER_DEVICE_Open(TRUE) < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_AO_DeInitDev(void)
{
    _MI_AO_InitGlobalData();

    return MI_SYSCALL_CLOSE();
}
