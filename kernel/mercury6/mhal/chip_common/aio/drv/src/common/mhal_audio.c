#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/mercury6/pub/hal_audio_sys.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/mercury6/pub/hal_audio_types.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_audio_datatype.h"
#include "../../inc/drv_audio.h"
#include "../../inc/audio_proc.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MHAL_SUCCESS (0)
#define MHAL_FAILURE (-1)
#define MHAL_AUDIO_ERR_AGAIN (-2)
#define MHAL_AUDIO_ERR_BITWIDTH (3)

#define AUD_DBG_LEVEL_ERROR 1
#define AUD_DBG_LEVEL_TRACE 3
#define AUD_DBG_LEVEL       AUD_DBG_LEVEL_ERROR

#define AUD_PRINTF(level, fmt, args...)       \
    do                                        \
    {                                         \
        if ((level) <= AUD_DBG_LEVEL)         \
            CamOsPrintf(fmt, ##args);         \
    } while (0)

#define ERRMSG(fmt, args...) CamOsPrintf("[AUDIO ERROR]" fmt, ##args)

MS_S32 MHAL_AUDIO_Init(void *pdata);
MS_S32 MHAL_AUDIO_DeInit(void);
MS_S32 MHAL_AUDIO_ConfigI2sOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_I2sCfg_t *pstI2sConfig);
MS_S32 MHAL_AUDIO_ConfigI2sIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_I2sCfg_t *pstI2sConfig);
MS_S32 MHAL_AUDIO_ConfigPcmOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig);
MS_S32 MHAL_AUDIO_ConfigPcmIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig);
MS_S32 MHAL_AUDIO_OpenPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_S32 MHAL_AUDIO_OpenPcmIn(MHAL_AUDIO_AiDev_e AinDevId);
MS_S32 MHAL_AUDIO_ClosePcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_S32 MHAL_AUDIO_ClosePcmIn(MHAL_AUDIO_AiDev_e AinDevId);
MS_S32 MHAL_AUDIO_StartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_S32 MHAL_AUDIO_StartPcmIn(MHAL_AUDIO_AiDev_e AinDevId);
MS_S32 MHAL_AUDIO_StopPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_S32 MHAL_AUDIO_StopPcmIn(MHAL_AUDIO_AiDev_e AinDevId);
MS_S32 MHAL_AUDIO_PausePcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_S32 MHAL_AUDIO_ResumePcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_S32 MHAL_AUDIO_ReadDataIn(MHAL_AUDIO_AiDev_e AinDevId, VOID *pRdBuffer, MS_U32 u32Size, MS_BOOL bBlock);
MS_S32 MHAL_AUDIO_WriteDataOut(MHAL_AUDIO_AoDev_e AoutDevId, VOID *pWrBuffer, MS_U32 u32Size, MS_BOOL bBlock);
MS_BOOL MHAL_AUDIO_IsPcmOutXrun(MHAL_AUDIO_AoDev_e AoutDevId);
MS_BOOL MHAL_AUDIO_IsPcmInXrun(MHAL_AUDIO_AiDev_e AinDevId);
MS_BOOL MHAL_AUDIO_PrepareToRestartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);
MS_BOOL MHAL_AUDIO_PrepareToRestartPcmIn(MHAL_AUDIO_AiDev_e AinDevId);
MS_S32 MHAL_AUDIO_SetGainOut(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch, MHAL_AUDIO_GainFading_e eFading);
MS_S32 MHAL_AUDIO_SetGainIn(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetAdcGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetDmicGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetSrcGain(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_GetPcmOutCurrDataLen(MHAL_AUDIO_AoDev_e AoutDevId, MS_U32 *len);
MS_S32 MHAL_AUDIO_GetPcmInCurrDataLen(MHAL_AUDIO_AiDev_e AinDevId, MS_U32 *len);
MS_S32 MHAL_AUDIO_GetPcmOutStartPts(MHAL_AUDIO_AoDev_e AoutDevId, MS_U64 *pu64AoStartPts);
MS_S32 MHAL_AUDIO_DmaSineGenOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_SineGenCfg_t SineGen);
MS_S32 MHAL_AUDIO_DmaSineGenIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_SineGenCfg_t SineGen);
MS_BOOL MHAL_AUDIO_AmpEnable(MS_BOOL bEnable, MS_S8 s8Ch);
MS_BOOL MHAL_AUDIO_DmaRdSwap(MS_BOOL bEnable);

static CamOsMutex_t _gtAudInitMutex;

static MHAL_AUDIO_PcmCfg_t _astOutPcmCfg[AUD_AO_DEV_NUM];

static MHAL_AUDIO_PcmCfg_t _astInPcmCfg[AUD_AI_DEV_NUM];

static MS_S16 _gnInitialed = 0;

static const MS_U16 _gaMicInCombineGainTable[22][2] =
{
    {0, 0},
    {1, 0},
    {2, 0},
    {3, 0},
    {4, 0},
    {5, 0},
    {6, 0},
    {7, 0},
    {8, 0},
    {9, 0},
    {8, 1},
    {9, 1},
    {2, 4},
    {3, 4},
    {2, 5},
    {3, 5},
    {4, 5},
    {5, 5},
    {6, 5},
    {7, 5},
    {8, 5},
    {9, 5},
};

MS_S32 MHAL_AUDIO_Init(void *pdata)
{
    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    CamOsMutexLock(&_gtAudInitMutex);

    if (_gnInitialed == 0)
    {
        DrvAudInit();

        AudioProcInit();
    }
    _gnInitialed++;

    CamOsMutexUnlock(&_gtAudInitMutex);

    return MHAL_SUCCESS;
}

MS_S32 MHAL_AUDIO_DeInit(void)
{
    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    CamOsMutexLock(&_gtAudInitMutex);

    if (_gnInitialed <= 0)
    {
        ERRMSG("in %s, not initialized\n", __FUNCTION__);
        CamOsMutexUnlock(&_gtAudInitMutex);
        return MHAL_FAILURE;
    }

    if (--_gnInitialed == 0)
    {
        AudioProcDeInit();

        DrvAudDeInit();
    }

    CamOsMutexUnlock(&_gtAudInitMutex);

    return MHAL_SUCCESS;
}

MS_S32 MHAL_AUDIO_ConfigI2sOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_I2sCfg_t *pstI2sConfig)
{
    AudI2sCfg_t tI2sCfg;
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId;
    int i;
    int i2s_if;
    BOOL use_i2s;
    void *i2sIf_cfg_private_data;
    const int (*mux_list_for_config_i2s)[2];
    int num_mux_config_i2s;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    i2s_if = card.ao_devs[dev].info->i2s_if;
    use_i2s = card.ao_devs[dev].info->use_i2s;
    i2sIf_cfg_private_data = card.ao_devs[dev].info->i2sIf_cfg_private_data;
    mux_list_for_config_i2s = card.ao_devs[dev].info->mux_list_for_config_i2s;
    num_mux_config_i2s = card.ao_devs[dev].info->num_mux_config_i2s;

    if (use_i2s != TRUE)
    {
        return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            tI2sCfg.eWidth = AUD_BITWIDTH_16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            tI2sCfg.eWidth = AUD_BITWIDTH_32;
            break;
        default:
            ERRMSG("in %s, bitwidth %d  error\n", __FUNCTION__, pstI2sConfig->eWidth);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eFmt)
    {
        case E_MHAL_AUDIO_I2S_FMT_I2S:
            tI2sCfg.eFormat = AUD_I2S_FMT_I2S;
            break;
        case E_MHAL_AUDIO_I2S_FMT_LEFT_JUSTIFY:
            tI2sCfg.eFormat = AUD_I2S_FMT_LEFT_JUSTIFY;
            break;
        default:
            ERRMSG("in %s, I2S format %d  error\n", __FUNCTION__, pstI2sConfig->eFmt);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->e4WireMode)
    {
        case E_MHAL_AUDIO_4WIRE_ON:
            tI2sCfg.eWireMode = AUD_I2S_WIRE_4;
            break;
        case E_MHAL_AUDIO_4WIRE_OFF:
            tI2sCfg.eWireMode = AUD_I2S_WIRE_6;
            break;
        default:
            ERRMSG("in %s, I2S wire mode %d  error\n", __FUNCTION__, pstI2sConfig->e4WireMode);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            tI2sCfg.eRate = AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            tI2sCfg.eRate = AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            tI2sCfg.eRate = AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            tI2sCfg.eRate = AUD_RATE_48K;
            break;
        default:
            ERRMSG("in %s, I2S Sample Rate %d  error\n", __FUNCTION__, pstI2sConfig->eRate);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eMode)
    {
        case E_MHAL_AUDIO_MODE_I2S_MASTER:
            tI2sCfg.eMode = AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
            tI2sCfg.eMode = AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_SLAVE;
            break;
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
            tI2sCfg.eMode = AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_MASTER;
            if ((pstI2sConfig->u16Channels != 4) && (pstI2sConfig->u16Channels != 8))
            {
                ERRMSG("in %s, channel %u  error\n", __FUNCTION__, pstI2sConfig->u16Channels);
                return MHAL_FAILURE;
            }
            break;
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            tI2sCfg.eMode = AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_SLAVE;
            if ((pstI2sConfig->u16Channels != 4) && (pstI2sConfig->u16Channels != 8))
            {
                ERRMSG("in %s, channel %u  error\n", __FUNCTION__, pstI2sConfig->u16Channels);
                return MHAL_FAILURE;
            }
            break;
        default:
            return MHAL_FAILURE;
    }

    if (pstI2sConfig->u16Channels % 2)
    {
        ERRMSG("in %s, pstI2sConfig->u16Channels = %d  error\n", __FUNCTION__, pstI2sConfig->u16Channels);
        return MHAL_FAILURE;
    }

    tI2sCfg.nChannelNum = pstI2sConfig->u16Channels;

    switch (pstI2sConfig->eMck)
    {
        case E_MHAL_AUDIO_MCK_NULL:
            tI2sCfg.eMck = AUD_I2S_MCK_NULL;
            break;
        case E_MHAL_AUDIO_MCK_12_288M:
            tI2sCfg.eMck = AUD_I2S_MCK_12_288M;
            break;
        case E_MHAL_AUDIO_MCK_16_384M:
            tI2sCfg.eMck = AUD_I2S_MCK_16_384M;
            break;
        case E_MHAL_AUDIO_MCK_18_432M:
            tI2sCfg.eMck = AUD_I2S_MCK_18_432M;
            break;
        case E_MHAL_AUDIO_MCK_24_576M:
            tI2sCfg.eMck = AUD_I2S_MCK_24_576M;
            break;
        case E_MHAL_AUDIO_MCK_24M:
            tI2sCfg.eMck = AUD_I2S_MCK_24M;
            break;
        case E_MHAL_AUDIO_MCK_48M:
            tI2sCfg.eMck = AUD_I2S_MCK_48M;
            break;
        default:
            ERRMSG("in %s, I2S Mck %d  error\n", __FUNCTION__, pstI2sConfig->eMck);
            return MHAL_FAILURE;
    }

    for (i = 0; i < num_mux_config_i2s; i++)
    {
        bRet &= DrvAudSetMux(mux_list_for_config_i2s[i][0], mux_list_for_config_i2s[i][1]);
    }

    tI2sCfg.pPriData = i2sIf_cfg_private_data;

    bRet &= DrvAudConfigI2s(i2s_if, &tI2sCfg);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ConfigI2sIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_I2sCfg_t *pstI2sConfig)
{
    AudI2sCfg_t tI2sCfg;
    MS_BOOL bRet = TRUE;
    int dev = AinDevId;
    int i;
    int i2s_if;
    BOOL use_i2s;
    void *i2sIf_cfg_private_data;
    const int (*mux_list_for_config_i2s)[2];
    int num_mux_config_i2s;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    i2s_if = card.ai_devs[dev].info->i2s_if;
    use_i2s = card.ai_devs[dev].info->use_i2s;
    i2sIf_cfg_private_data = card.ai_devs[dev].info->i2sIf_cfg_private_data;
    mux_list_for_config_i2s = card.ai_devs[dev].info->mux_list_for_config_i2s;
    num_mux_config_i2s = card.ai_devs[dev].info->num_mux_config_i2s;

    if (use_i2s != TRUE)
    {
        return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            tI2sCfg.eWidth = AUD_BITWIDTH_16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            tI2sCfg.eWidth = AUD_BITWIDTH_32;
            break;
        default:
            ERRMSG("in %s, bitwidth %d  error\n", __FUNCTION__, pstI2sConfig->eWidth);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eFmt)
    {
        case E_MHAL_AUDIO_I2S_FMT_I2S:
            tI2sCfg.eFormat = AUD_I2S_FMT_I2S;
            break;
        case E_MHAL_AUDIO_I2S_FMT_LEFT_JUSTIFY:
            tI2sCfg.eFormat = AUD_I2S_FMT_LEFT_JUSTIFY;
            break;
        default:
            ERRMSG("in %s, I2S format %d  error\n", __FUNCTION__, pstI2sConfig->eFmt);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->e4WireMode)
    {
        case E_MHAL_AUDIO_4WIRE_ON:
            tI2sCfg.eWireMode = AUD_I2S_WIRE_4;
            break;
        case E_MHAL_AUDIO_4WIRE_OFF:
            tI2sCfg.eWireMode = AUD_I2S_WIRE_6;
            break;
        default:
            ERRMSG("in %s, I2S wire mode %d  error\n", __FUNCTION__, pstI2sConfig->e4WireMode);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eMck)
    {
        case E_MHAL_AUDIO_MCK_NULL:
            tI2sCfg.eMck = AUD_I2S_MCK_NULL;
            break;
        case E_MHAL_AUDIO_MCK_12_288M:
            tI2sCfg.eMck = AUD_I2S_MCK_12_288M;
            break;
        case E_MHAL_AUDIO_MCK_16_384M:
            tI2sCfg.eMck = AUD_I2S_MCK_16_384M;
            break;
        case E_MHAL_AUDIO_MCK_18_432M:
            tI2sCfg.eMck = AUD_I2S_MCK_18_432M;
            break;
        case E_MHAL_AUDIO_MCK_24_576M:
            tI2sCfg.eMck = AUD_I2S_MCK_24_576M;
            break;
        case E_MHAL_AUDIO_MCK_24M:
            tI2sCfg.eMck = AUD_I2S_MCK_24M;
            break;
        case E_MHAL_AUDIO_MCK_48M:
            tI2sCfg.eMck = AUD_I2S_MCK_48M;
            break;
        default:
            ERRMSG("in %s, I2S Mck %d  error\n", __FUNCTION__, pstI2sConfig->eMck);
            return MHAL_FAILURE;
    }

    switch (pstI2sConfig->eRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            tI2sCfg.eRate = AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            tI2sCfg.eRate = AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            tI2sCfg.eRate = AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            tI2sCfg.eRate = AUD_RATE_48K;
            break;
        default:
            ERRMSG("in %s, I2S Sample Rate %d  error\n", __FUNCTION__, pstI2sConfig->eRate);
            return MHAL_FAILURE;
    }

    tI2sCfg.nChannelNum = pstI2sConfig->u16Channels;

    switch (pstI2sConfig->eMode)
    {
        case E_MHAL_AUDIO_MODE_I2S_MASTER:
            tI2sCfg.eMode = AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
            tI2sCfg.eMode = AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_SLAVE;
            break;
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
            tI2sCfg.eMode = AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_MASTER;
            if ((tI2sCfg.nChannelNum != 4) && (tI2sCfg.nChannelNum != 8))
            {
                ERRMSG("in %s, channel %u  error\n", __FUNCTION__, tI2sCfg.nChannelNum);
                return MHAL_FAILURE;
            }
            break;
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            tI2sCfg.eMode = AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode = AUD_I2S_MSMODE_SLAVE;
            if ((tI2sCfg.nChannelNum != 4) && (tI2sCfg.nChannelNum != 8))
            {
                ERRMSG("in %s, channel %u  error\n", __FUNCTION__, tI2sCfg.nChannelNum);
                return MHAL_FAILURE;
            }
            break;
        default:
            break;
    }

    if (tI2sCfg.nChannelNum % 2)
    {
        ERRMSG("in %s, pstI2sConfig->u16Channels = %d  error\n", __FUNCTION__, tI2sCfg.nChannelNum);
        return MHAL_FAILURE;
    }

    for (i = 0; i < num_mux_config_i2s; i++)
    {
        bRet &= DrvAudSetMux(mux_list_for_config_i2s[i][0], mux_list_for_config_i2s[i][1]);
    }

    tI2sCfg.pPriData = i2sIf_cfg_private_data;

    bRet &= DrvAudConfigI2s(i2s_if, &tI2sCfg);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ConfigPcmOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    MS_BOOL bRet = TRUE;
    DmaParam_t tParam;
    int i;
    int dev = AoutDevId, dma;
    u16 nBitWidth;
    const int (*mux_list_for_config_pcm)[2];
    int num_mux_config_pcm;
    BOOL use_mch;
    const struct audio_info_mch *info_mch;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;
    mux_list_for_config_pcm = card.ao_devs[dev].info->mux_list_for_config_pcm;
    num_mux_config_pcm = card.ao_devs[dev].info->num_mux_config_pcm;
    use_mch = card.ao_devs[dev].info->use_mch;
    info_mch = card.ao_devs[dev].info->info_mch;

    switch (pstDmaConfig->eWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            nBitWidth = 16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            nBitWidth = 32;
            break;
        default:
            return MHAL_AUDIO_ERR_BITWIDTH;
    }

    tParam.pDmaBuf = pstDmaConfig->pu8DmaArea;
    tParam.nPhysDmaAddr = (u32)pstDmaConfig->phyDmaAddr;
    tParam.nBufferSize = pstDmaConfig->u32BufferSize;
    tParam.nChannels = pstDmaConfig->u16Channels;
    tParam.nBitWidth = nBitWidth;
    tParam.nSampleRate = pstDmaConfig->eRate;
    tParam.nPeriodSize = pstDmaConfig->u32PeriodSize;
    tParam.nStartThres = pstDmaConfig->u32StartThres;
    tParam.nInterleaved = pstDmaConfig->bInterleaved;

    if (use_mch == TRUE)
        tParam.private = (void *)info_mch;
    else
        tParam.private = NULL;

    if (pstDmaConfig->u16Channels == 1)
    {
        bRet &= DrvAudMonoEnable(dma, TRUE);
    }
    else
    {
        bRet &= DrvAudMonoEnable(dma, FALSE);
    }

    for (i = 0; i < num_mux_config_pcm; i++)
    {
        bRet &= DrvAudSetMux(mux_list_for_config_pcm[i][0], mux_list_for_config_pcm[i][1]);
    }

    bRet &= DrvAudConfigDmaParam(dma, &tParam);

    if (bRet)
    {
        gAudProInfoAoList[dev].channels = pstDmaConfig->u16Channels;
        gAudProInfoAoList[dev].bit_width = nBitWidth;

        memcpy(&_astOutPcmCfg[dev], pstDmaConfig, sizeof(MHAL_AUDIO_PcmCfg_t));
        return MHAL_SUCCESS;
    }

    return MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ConfigPcmIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    MS_BOOL bRet = TRUE;
    DmaParam_t tParam;
    DigMicParam_t tDigMicParam;
    AecParam_t tAecParam;
    int i;
    int dev = AinDevId, dma;
    u16 nBitWidth;
    const int (*mux_list_for_config_pcm)[2];
    int num_mux_config_pcm;
    BOOL use_mch;
    const struct audio_info_mch *info_mch;
    BOOL use_dmic;
    BOOL use_atop;
    int adc_sel;
    BOOL use_aec;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;
    mux_list_for_config_pcm = card.ai_devs[dev].info->mux_list_for_config_pcm;
    num_mux_config_pcm = card.ai_devs[dev].info->num_mux_config_pcm;
    use_mch = card.ai_devs[dev].info->use_mch;
    info_mch = card.ai_devs[dev].info->info_mch;
    use_dmic = card.ai_devs[dev].info->use_dmic;
    use_atop = card.ai_devs[dev].info->use_atop;
    adc_sel = card.ai_devs[dev].info->adc_sel;
    use_aec = card.ai_devs[dev].info->use_aec;

    switch (pstDmaConfig->eWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            nBitWidth = 16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            nBitWidth = 32;
            break;
        default:
            return MHAL_FAILURE;
    }

    tParam.pDmaBuf = pstDmaConfig->pu8DmaArea;
    tParam.nPhysDmaAddr = (u32)pstDmaConfig->phyDmaAddr;
    tParam.nBufferSize = pstDmaConfig->u32BufferSize;
    tParam.nChannels = pstDmaConfig->u16Channels;
    tParam.nPeriodSize = pstDmaConfig->u32PeriodSize;
    tParam.nBitWidth = nBitWidth;
    tParam.nSampleRate = pstDmaConfig->eRate;
    tParam.nStartThres = 1;
    tParam.nInterleaved = pstDmaConfig->bInterleaved;

    tDigMicParam.nChannels = pstDmaConfig->u16Channels;
    tDigMicParam.nBitWidth = nBitWidth;
    tDigMicParam.nSampleRate = pstDmaConfig->eRate;

    tAecParam.nSampleRate = pstDmaConfig->eRate;

    if ((pstDmaConfig->u16Channels != 1) && (pstDmaConfig->u16Channels != 2)
        && (pstDmaConfig->u16Channels != 4) && (pstDmaConfig->u16Channels != 8))
    {
        ERRMSG("In function %s, Device Id = %d, Channel not support !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    if (nBitWidth != 16)
    {
        ERRMSG("In function %s, Device Id = %d, BitWidth not support !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    if (use_mch == TRUE)
        tParam.private = (void *)info_mch;
    else
        tParam.private = NULL;

    if (use_atop == TRUE)
    {
        if (adc_sel != AUD_ADC_SEL_NULL)
        {
            bRet &= DrvAudAdcSetMux(adc_sel);
        }
    }

    if (pstDmaConfig->u16Channels == 1)
    {
        bRet &= DrvAudMonoEnable(dma, TRUE);
    }
    else
    {
        bRet &= DrvAudMonoEnable(dma, FALSE);
    }

    for (i = 0; i < num_mux_config_pcm; i++)
    {
        bRet &= DrvAudSetMux(mux_list_for_config_pcm[i][0], mux_list_for_config_pcm[i][1]);
    }

    if (use_dmic == TRUE)
    {
        bRet &= DrvAudConfigDigMicParam(&tDigMicParam);
    }

    if (use_aec == TRUE)
    {
        bRet &= DrvAudConfigAecParam(&tAecParam);
    }

    bRet &= DrvAudConfigDmaParam(dma, &tParam);

    if (bRet)
    {
        gAudProInfoAiList[dev].channels = pstDmaConfig->u16Channels;
        gAudProInfoAiList[dev].bit_width = nBitWidth;

        memcpy(&_astInPcmCfg[dev], pstDmaConfig, sizeof(MHAL_AUDIO_PcmCfg_t));
        return MHAL_SUCCESS;
    }

    return MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_OpenPcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;
    int i2s_if;
    BOOL use_i2s;
    int atop_path;
    BOOL use_atop;
    BOOL use_hdmi;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;
    i2s_if = card.ao_devs[dev].info->i2s_if;
    use_i2s = card.ao_devs[dev].info->use_i2s;
    atop_path = card.ao_devs[dev].info->atop_path;
    use_atop = card.ao_devs[dev].info->use_atop;
    use_hdmi = card.ao_devs[dev].info->use_hdmi;

    bRet &= DrvAudOpenDma(dma);

    if (use_atop == TRUE)
    {
        bRet &= DrvAudEnableAtop(atop_path, TRUE);
    }

    if (use_i2s == TRUE)
    {
        bRet &= DrvAudEnableI2s(i2s_if, TRUE);
    }

    if (use_hdmi == TRUE)
    {
        bRet &= DrvAudEnableHdmi(TRUE);
    }

    bRet &= DrvAudPrepareDma(dma);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_OpenPcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;
    int i2s_if;
    BOOL use_i2s;
    int atop_path;
    BOOL use_atop;
    BOOL use_dmic;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;
    i2s_if = card.ai_devs[dev].info->i2s_if;
    use_i2s = card.ai_devs[dev].info->use_i2s;
    atop_path = card.ai_devs[dev].info->atop_path;
    use_atop = card.ai_devs[dev].info->use_atop;
    use_dmic = card.ai_devs[dev].info->use_dmic;

    if (use_dmic == TRUE)
    {
        bRet &= DrvAudDigMicEnable(TRUE);
    }

    bRet &= DrvAudOpenDma(dma);

    if (use_atop == TRUE)
    {
        bRet &= DrvAudEnableAtop(atop_path, TRUE);
    }

    if (use_i2s == TRUE)
    {
        bRet &= DrvAudEnableI2s(i2s_if, TRUE);
    }

    bRet &= DrvAudPrepareDma(dma);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ClosePcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;
    int i2s_if;
    BOOL use_i2s;
    int atop_path;
    BOOL use_atop;
    BOOL use_hdmi;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;
    i2s_if = card.ao_devs[dev].info->i2s_if;
    use_i2s = card.ao_devs[dev].info->use_i2s;
    atop_path = card.ao_devs[dev].info->atop_path;
    use_atop = card.ao_devs[dev].info->use_atop;
    use_hdmi = card.ao_devs[dev].info->use_hdmi;

    bRet &= DrvAudCloseDma(dma);

    if (use_atop == TRUE)
    {
        bRet &= DrvAudEnableAtop(atop_path, FALSE);
    }

    if (use_i2s == TRUE)
    {
        bRet &= DrvAudEnableI2s(i2s_if, FALSE);
    }

    if (use_hdmi == TRUE)
    {
        bRet &= DrvAudEnableHdmi(FALSE);
    }

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ClosePcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;
    int i2s_if;
    BOOL use_i2s;
    int atop_path;
    BOOL use_atop;
    BOOL use_dmic;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;
    i2s_if = card.ai_devs[dev].info->i2s_if;
    use_i2s = card.ai_devs[dev].info->use_i2s;
    atop_path = card.ai_devs[dev].info->atop_path;
    use_atop = card.ai_devs[dev].info->use_atop;
    use_dmic = card.ai_devs[dev].info->use_dmic;

    if (use_dmic == TRUE)
    {
        bRet &= DrvAudDigMicEnable(FALSE);
    }

    bRet &= DrvAudCloseDma(dma);

    if (use_atop == TRUE)
    {
        bRet &= DrvAudEnableAtop(atop_path, FALSE);
    }

    if (use_i2s == TRUE)
    {
        bRet &= DrvAudEnableI2s(i2s_if, FALSE);
    }

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_StartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudStartDma(dma);

    if (bRet)
    {
        gAudProInfoAoList[dev].enable = TRUE;
    }

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_StartPcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;

    bRet &= DrvAudStartDma(dma);

    if (bRet)
    {
        gAudProInfoAiList[dev].enable = TRUE;
    }

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_StopPcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudStopDma(dma);

    if (bRet)
    {
        gAudProInfoAoList[dev].enable = FALSE;
    }

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_StopPcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;

    bRet &= DrvAudStopDma(dma);

    if (bRet)
    {
        gAudProInfoAiList[dev].enable = FALSE;
    }

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_PausePcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudPauseDma(dma);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ResumePcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudResumeDma(dma);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ReadDataIn(MHAL_AUDIO_AiDev_e AinDevId, VOID *pRdBuffer, MS_U32 u32Size, MS_BOOL bBlock)
{
    MS_S32 s32Err;
    int dev = AinDevId, dma;
    MS_U64 *pu64AiPts;
    MS_U64 u64AiPts = 0;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;
    pu64AiPts = &u64AiPts;

    s32Err = DrvAudReadPcm(dma, pRdBuffer, u32Size, bBlock, pu64AiPts);

    if (s32Err < 0)
    {
        if (s32Err == -EAGAIN)
        {
            return MHAL_AUDIO_ERR_AGAIN;
        }
        else
        {
            return MHAL_FAILURE;
        }
    }

    return s32Err;
}

MS_S32 MHAL_AUDIO_WriteDataOut(MHAL_AUDIO_AoDev_e AoutDevId, VOID *pWrBuffer, MS_U32 u32Size, MS_BOOL bBlock)
{
    MS_S32 s32Err;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    s32Err = DrvAudWritePcm(dma, pWrBuffer, u32Size, bBlock);

    if (s32Err < 0)
    {
        if (s32Err == -EAGAIN)
        {
            return MHAL_AUDIO_ERR_AGAIN;
        }
        else
        {
            return MHAL_FAILURE;
        }
    }

    return s32Err;
}

MS_BOOL MHAL_AUDIO_IsPcmOutXrun(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet = DrvAudIsXrun(dma);

    if (bRet)
    {
        DrvAudPrepareDma(dma);
    }

    return bRet;
}

MS_BOOL MHAL_AUDIO_IsPcmInXrun(MHAL_AUDIO_AiDev_e AinDevId)
{
    MS_BOOL bRet;
    int dev = AinDevId, dma;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;

    bRet = DrvAudIsXrun(dma);

    if (bRet)
    {
        DrvAudPrepareDma(dma);
    }

    return bRet;
}

MS_BOOL MHAL_AUDIO_PrepareToRestartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudStopDma(dma);
    bRet &= DrvAudPrepareDma(dma);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_BOOL MHAL_AUDIO_PrepareToRestartPcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;

    bRet &= DrvAudStopDma(dma);
    bRet &= DrvAudPrepareDma(dma);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_SetGainOut(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch, MHAL_AUDIO_GainFading_e eFading)
{
    int i;
    int dev = AoutDevId;
    int num_dpga;
    const int *dpga_list;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dpga_list = card.ao_devs[dev].info->dpga_list;
    num_dpga = card.ao_devs[dev].info->num_dpga;

    if ((num_dpga <= 0) || (dpga_list == NULL))
    {
        ERRMSG("In function %s, Device Id = %d, DPGA not support !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    for (i = 0; i < num_dpga; i++)
    {
        if (!DrvAudDpgaSetGainFading(dpga_list[i], eFading, s8Ch))
        {
            return MHAL_FAILURE;
        }
    }

    for (i = 0; i < num_dpga; i++)
    {
        if (!DrvAudDpgaSetGain(dpga_list[i], s16Gain, s8Ch))
        {
            return MHAL_FAILURE;
        }
    }

    return MHAL_SUCCESS;
}

MS_S32 MHAL_AUDIO_SetGainIn(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch)
{
    int i;
    int dev = AinDevId;
    int num_dpga;
    const int *dpga_list;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dpga_list = card.ai_devs[dev].info->dpga_list;
    num_dpga = card.ai_devs[dev].info->num_dpga;

    if ((num_dpga <= 0) || (dpga_list == NULL))
    {
        ERRMSG("In function %s, Device Id = %d, DPGA not support !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    for (i = 0; i < num_dpga; i++)
    {
        if (!DrvAudDpgaSetGain(dpga_list[i], s16Gain, s8Ch))
        {
            return MHAL_FAILURE;
        }
    }

    return MHAL_SUCCESS;
}

MS_S32 MHAL_AUDIO_SetAdcGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch)
{
    int dev = AinDevId;
    BOOL use_atop;
    U16 adc_gain;
    U16 pre_gain;
    int adc_sel;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    use_atop = card.ai_devs[dev].info->use_atop;
    adc_sel = card.ai_devs[dev].info->adc_sel;

    if ((s16Gain < 0) || (s16Gain > 21))
    {
        ERRMSG("%s unsupported Gain (0~21)\n", __FUNCTION__);
        return MHAL_FAILURE;
    }

    adc_gain = _gaMicInCombineGainTable[s16Gain][0];
    pre_gain = _gaMicInCombineGainTable[s16Gain][1];

    if (use_atop)
    {
        switch (adc_sel)
        {
            case AUD_ADC_SEL_MICIN:
                if (!DrvAudSetAdcGain(AUD_ADC_SEL_MICIN, adc_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                if (!DrvAudSetMicAmpGain(AUD_ADC_SEL_MICIN, pre_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                break;

            case AUD_ADC_SEL_MICIN2:
                if (!DrvAudSetAdcGain(AUD_ADC_SEL_MICIN2, adc_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                if (!DrvAudSetMicAmpGain(AUD_ADC_SEL_MICIN2, pre_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                break;

            case AUD_ADC_SEL_MICIN_4CH:
                if (!DrvAudSetAdcGain(AUD_ADC_SEL_MICIN_4CH, adc_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                if (!DrvAudSetMicAmpGain(AUD_ADC_SEL_MICIN_4CH, pre_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                break;

            case AUD_ADC_SEL_LINEIN:
                if (!DrvAudSetAdcGain(AUD_ADC_SEL_LINEIN, adc_gain, s8Ch))
                {
                    return MHAL_FAILURE;
                }
                break;

            default:
                return MHAL_FAILURE;
        }

        return MHAL_SUCCESS;
    }

    return MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_SetDmicGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch)
{
    int dev = AinDevId;
    BOOL use_dmic;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    use_dmic = card.ai_devs[dev].info->use_dmic;

    if (use_dmic == TRUE)
    {
        if (!DrvAudSetDigMicGain(s16Gain, s8Ch))
        {
            return MHAL_FAILURE;
        }

        return MHAL_SUCCESS;
    }

    return MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_SetSrcGain(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch)
{
    int dev = AoutDevId;
    BOOL use_src_dpga;
    int src_dpga;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    use_src_dpga = card.ao_devs[dev].info->use_src_dpga;
    src_dpga = card.ao_devs[dev].info->src_dpga;

    if (use_src_dpga != TRUE)
    {
        ERRMSG("In function %s, Device Id = %d, DPGA not support !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    if (!DrvAudDpgaSetGain(src_dpga, s16Gain, s8Ch))
    {
        return MHAL_FAILURE;
    }

    return MHAL_SUCCESS;
}

MS_S32 MHAL_AUDIO_GetPcmOutCurrDataLen(MHAL_AUDIO_AoDev_e AoutDevId, MS_U32 *len)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudGetBufCurrDataLen(dma, len);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_GetPcmInCurrDataLen(MHAL_AUDIO_AiDev_e AinDevId, MS_U32 *len)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;

    bRet &= DrvAudGetBufCurrDataLen(dma, len);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_GetPcmOutStartPts(MHAL_AUDIO_AoDev_e AoutDevId, MS_U64 *pu64AoStartPts)
{
    MS_BOOL bRet = TRUE;
    MS_U64 u64TempPts;
    int dev = AoutDevId, dma;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;

    bRet &= DrvAudGetStartPts(dma, &u64TempPts);

    *pu64AoStartPts = u64TempPts;

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_DmaSineGenOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_SineGenCfg_t SineGen)
{
    MS_BOOL bRet = TRUE;
    int dev = AoutDevId, dma;
    BOOL enable;
    U8 freq, gain;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ao_devs[dev].info->dma;
    enable = SineGen.bEnable;
    freq = SineGen.u8Freq;
    gain = SineGen.u8Gain;

    bRet &= DrvAudDmaSineGen(dma, enable, freq, gain);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_DmaSineGenIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_SineGenCfg_t SineGen)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;
    BOOL enable;
    U8 freq, gain;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }

    dma = card.ai_devs[dev].info->dma;
    enable = SineGen.bEnable;
    freq = SineGen.u8Freq;
    gain = SineGen.u8Gain;

    bRet &= DrvAudDmaSineGen(dma, enable, freq, gain);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_BOOL MHAL_AUDIO_AmpEnable(MS_BOOL bEnable, MS_S8 s8Ch)
{
    MS_BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= DrvAudEnableAmp(bEnable, s8Ch);

    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_BOOL MHAL_AUDIO_DmaRdSwap(MS_BOOL bEnable)
{
    DrvAudAoSwap(bEnable);

    return MHAL_SUCCESS;
}
