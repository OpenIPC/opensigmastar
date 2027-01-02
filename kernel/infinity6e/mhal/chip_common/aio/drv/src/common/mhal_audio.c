#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/infinity6e/pub/hal_audio_types.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_audio_datatype.h"
#include "../../inc/drv_audio.h"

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
MS_S32 MHAL_AUDIO_SetGainOut(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetGainIn(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetAdcGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetDmicGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_SetSrcGain(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch);
MS_S32 MHAL_AUDIO_GetPcmOutCurrDataLen(MHAL_AUDIO_AoDev_e AoutDevId, MS_U32 *len);
MS_S32 MHAL_AUDIO_GetPcmInCurrDataLen(MHAL_AUDIO_AiDev_e AinDevId, MS_U32 *len);
MS_S32 MHAL_AUDIO_GetPcmOutStartPts(MHAL_AUDIO_AoDev_e AoutDevId, MS_U64 *pu64AoStartPts);
MS_S32 MHAL_AUDIO_DmaSineGenOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_SineGenCfg_t SineGen);
MS_S32 MHAL_AUDIO_DmaSineGenIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_SineGenCfg_t SineGen);

static CamOsMutex_t _gtAudInitMutex;

static MHAL_AUDIO_PcmCfg_t _astOutPcmCfg[2];

static MHAL_AUDIO_PcmCfg_t _astInPcmCfg[5];

static MS_S16 _gnInitialed;

static const MS_U16 _gaMicInCombineGainTable[22][2] = {
    {0},
    {1},
    {2},
    {3},
    {4},
    {5},
    {6},
    {7},
    {8},
    {9},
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
    CamOsMutexLock(&_gtAudInitMutex);
    if (_gnInitialed == 0)
        DrvAudInit();
    _gnInitialed++;
    if (_gnInitialed > 2)
    {
        CamOsPrintf("[AUDIO ERROR]in %s, Open too much device !!!\n", __FUNCTION__);
        CamOsMutexUnlock(&_gtAudInitMutex);
        return -1;
    }
    CamOsMutexUnlock(&_gtAudInitMutex);
    return 0;
}

MS_S32 MHAL_AUDIO_DeInit(void)
{
    CamOsMutexLock(&_gtAudInitMutex);
    _gnInitialed--;
    if (_gnInitialed == 0)
        DrvAudDeInit();
    if (_gnInitialed < 0)
    {
        CamOsPrintf("[AUDIO ERROR]in %s, No more Device !!!\n", __FUNCTION__);
        _gnInitialed = 0;
        CamOsMutexUnlock(&_gtAudInitMutex);
        return -1;
    }
    CamOsMutexUnlock(&_gtAudInitMutex);
    return 0;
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
    void *i2sIf_cfg_private_data;

    const int (*mux_list_for_config_i2s)[2];
    int num_mux_config_i2s;
    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }
    i2s_if = card.ai_devs[dev].info->i2s_if;
    i2sIf_cfg_private_data = card.ai_devs[dev].info->i2sIf_cfg_private_data;
    mux_list_for_config_i2s = card.ai_devs[dev].info->mux_list_for_config_i2s;
    num_mux_config_i2s = card.ai_devs[dev].info->num_mux_config_i2s;
    if (card.ai_devs[dev].info->use_i2s != TRUE)
        return MHAL_FAILURE;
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
        bRet &= DrvAudSetMux(mux_list_for_config_i2s[i][0], mux_list_for_config_i2s[i][1]);
    tI2sCfg.pPriData = i2sIf_cfg_private_data;
    bRet &= DrvAudConfigI2s(i2s_if, &tI2sCfg);
    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_ConfigPcmOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    u32 uVar2;
    BOOL BVar3;
    struct audio_ao_dev_info *paVar6;
    u32 uVar8;

    int (*paiVar9) [2];
    int iVar10;
    AudDmaChn_e eDmaChannel;
    int iVar11;
    DmaParam_t tParam;
    uVar2 = AoutDevId;
    if ((int)uVar2 >= card.num_ao_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, uVar2);
    }
    else
    {
        if (pstDmaConfig->eWidth != E_MHAL_AUDIO_BITWIDTH_16)
        {
            if (pstDmaConfig->eWidth != E_MHAL_AUDIO_BITWIDTH_32)
                return 3;
            tParam.nBitWidth = 0x20;
        }
        else
            tParam.nBitWidth = 0x10;
        tParam.nChannels = pstDmaConfig->u16Channels;
        tParam.pDmaBuf = pstDmaConfig->pu8DmaArea;
        paVar6 = card.ao_devs[uVar2].info;
        eDmaChannel = paVar6->dma;
        tParam.nPhysDmaAddr = (u32)pstDmaConfig->phyDmaAddr;
        paiVar9 = paVar6->mux_list_for_config_pcm;
        iVar10 = paVar6->num_mux_config_pcm;
        tParam.private = paVar6->info_mch;
        tParam.nBufferSize = pstDmaConfig->u32BufferSize;
        if (paVar6->use_mch != 1)
            tParam.private = NULL;
        tParam.nSampleRate = pstDmaConfig->eRate;
        tParam.nPeriodSize = pstDmaConfig->u32PeriodSize;
        tParam.nStartThres = pstDmaConfig->u32StartThres;
        tParam.nInterleaved = (u16)pstDmaConfig->bInterleaved;
        BVar3 = DrvAudMonoEnable(eDmaChannel,(u32)(tParam.nChannels == 1));
        uVar8 = BVar3 & 1;
        for (iVar11 = 0; iVar11 < iVar10; iVar11 = iVar11 + 1)
        {
            BVar3 = DrvAudSetMux((*paiVar9)[0],(u8)(*paiVar9)[1]);
            uVar8 = uVar8 & BVar3;
            paiVar9 = paiVar9 + 1;
        }
        BVar3 = DrvAudConfigDmaParam(eDmaChannel,&tParam);
        if ((uVar8 & BVar3) != 0)
        {
            _astOutPcmCfg[uVar2] = *pstDmaConfig;
            return 0;
        }
    }
    return -1;
}

MS_S32 MHAL_AUDIO_ConfigPcmIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    u32 uVar2;
    char *pcVar3;
    BOOL BVar4;
    struct audio_ai_dev_info *paVar5;
    BOOL BVar6;
    BOOL BVar9;

    int (*paiVar11) [2];
    AudDmaChn_e eDmaChannel;
    int iVar12;
    u32 uVar13;
    int iVar14;
    AecParam_t tAecParam;
    DigMicParam_t tDigMicParam;
    DmaParam_t tParam;
    uVar2 = AinDevId;
    if ((int)uVar2 < card.num_ai_devs)
    {
        if (pstDmaConfig->eWidth != E_MHAL_AUDIO_BITWIDTH_16)
        {
            if (pstDmaConfig->eWidth != E_MHAL_AUDIO_BITWIDTH_32)
                return -1;
            tDigMicParam.nBitWidth = 0x20;
        }
        else
            tDigMicParam.nBitWidth = 0x10;
        tParam.nPeriodSize = pstDmaConfig->u32PeriodSize;
        paVar5 = card.ai_devs[uVar2].info;
        BVar9 = paVar5->use_dmic;
        eDmaChannel = paVar5->dma;
        paiVar11 = paVar5->mux_list_for_config_pcm;
        iVar12 = paVar5->num_mux_config_pcm;
        tParam.private = paVar5->info_mch;
        BVar6 = paVar5->use_aec;
        tAecParam.nSampleRate = pstDmaConfig->eRate;
        tParam.pDmaBuf = pstDmaConfig->pu8DmaArea;
        tParam.nPhysDmaAddr = pstDmaConfig->phyDmaAddr;
        tParam.nStartThres = 1;
        tParam.nInterleaved = pstDmaConfig->bInterleaved;
        tParam.nBufferSize = pstDmaConfig->u32BufferSize;
        tDigMicParam.nChannels = pstDmaConfig->u16Channels;
        tDigMicParam.nSampleRate = tAecParam.nSampleRate;
        tParam.nChannels = tDigMicParam.nChannels;
        tParam.nBitWidth = tDigMicParam.nBitWidth;
        tParam.nSampleRate = tAecParam.nSampleRate;
        if ((tDigMicParam.nChannels < 9) && ((int)((0x116U >> (tDigMicParam.nChannels & 0xff)) << 0x1f) < 0))
        {
            if (tDigMicParam.nBitWidth == 0x10)
            {
                if (paVar5->use_mch != 1)
                    tParam.private = NULL;
                if (paVar5->use_atop != 1)
                {
                    uVar13 = 1;
                }
                else if (paVar5->adc_sel != AUD_ADC_SEL_NULL)
                {
                    BVar4 = DrvAudAdcSetMux(paVar5->adc_sel);
                    uVar13 = BVar4 & 1;
                }
                else
                    uVar13 = 1;
                BVar4 = DrvAudMonoEnable(eDmaChannel,(u32)(pstDmaConfig->u16Channels == 1));
                uVar13 = uVar13 & BVar4;
                for (iVar14 = 0; iVar14 < iVar12; iVar14 = iVar14 + 1)
                {
                    BVar4 = DrvAudSetMux((*paiVar11)[0],(u8)(*paiVar11)[1]);
                    uVar13 = uVar13 & BVar4;
                    paiVar11 = paiVar11 + 1;
                }
                if (BVar9 == 1)
                {
                    BVar9 = DrvAudConfigDigMicParam(&tDigMicParam);
                    uVar13 = uVar13 & BVar9;
                }
                if (BVar6 == 1)
                {
                    BVar6 = DrvAudConfigAecParam(&tAecParam);
                    uVar13 = uVar13 & BVar6;
                }
                BVar6 = DrvAudConfigDmaParam(eDmaChannel,&tParam);
                if ((uVar13 & BVar6) == 0)
                    return -1;
                _astInPcmCfg[uVar2] = *pstDmaConfig;
                return 0;
            }
            pcVar3 = "[AUDIO ERROR]In function %s, Device Id = %d, BitWidth not support !\n";
        }
        else
            pcVar3 = "[AUDIO ERROR]In function %s, Device Id = %d, Channel not support !\n";
    }
    else
        pcVar3 = "[AUDIO ERROR]In function %s, Device Id = %d, Error !\n";
    CamOsPrintf(pcVar3,__FUNCTION__,uVar2);
    return -1;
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
        bRet &= DrvAudEnableAtop(atop_path, TRUE);
    if (use_i2s == TRUE)
        bRet &= DrvAudEnableI2s(i2s_if, TRUE);
    if (use_hdmi == TRUE)
        bRet &= DrvAudEnableHdmi(TRUE);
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
    if (card.ai_devs[dev].info->use_dmic == TRUE)
        bRet &= DrvAudDigMicEnable(TRUE);
    bRet &= DrvAudOpenDma(dma);
    if (use_atop == TRUE)
        bRet &= DrvAudEnableAtop(atop_path, TRUE);
    if (use_i2s == TRUE)
        bRet &= DrvAudEnableI2s(i2s_if, TRUE);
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
        bRet &= DrvAudEnableAtop(atop_path, FALSE);
    if (use_i2s == TRUE)
        bRet &= DrvAudEnableI2s(i2s_if, FALSE);
    if (use_hdmi == TRUE)
        bRet &= DrvAudEnableHdmi(FALSE);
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
    if (card.ai_devs[dev].info->use_dmic == TRUE)
        bRet &= DrvAudDigMicEnable(FALSE);
    bRet &= DrvAudCloseDma(dma);
    if (use_atop == TRUE)
        bRet &= DrvAudEnableAtop(atop_path, FALSE);
    if (use_i2s == TRUE)
        bRet &= DrvAudEnableI2s(i2s_if, FALSE);
    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_StartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    if (AoutDevId >= card.num_ao_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, AoutDevId);
        return -1;
    }
    return (DrvAudStartDma((card.ao_devs[AoutDevId].info)->dma) & 1) - 1;
}

MS_S32 MHAL_AUDIO_StartPcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    if (AinDevId >= card.num_ai_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, AinDevId);
        return -1;
    }
    return (DrvAudStartDma((card.ai_devs[AinDevId].info)->dma) & 1) - 1;
}

MS_S32 MHAL_AUDIO_StopPcmOut(MHAL_AUDIO_AoDev_e AoutDevId)
{
    if (AoutDevId >= card.num_ao_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, AoutDevId);
        return -1;
    }
    return (DrvAudStopDma((card.ao_devs[AoutDevId].info)->dma) & 1) - 1;
}

MS_S32 MHAL_AUDIO_StopPcmIn(MHAL_AUDIO_AiDev_e AinDevId)
{
    if (AinDevId >= card.num_ai_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, AinDevId);
        return -1;
    }
    return (DrvAudStopDma((card.ai_devs[AinDevId].info)->dma) & 1) - 1;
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
    u32 uVar1;
    MS_S32 MVar2;
    u64 u64TimeStamp;

    uVar1 = (u32)AinDevId;
    u64TimeStamp = 0;
    if ((int)uVar1 >= card.num_ai_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, uVar1);
        return -1;
    }
    MVar2 = DrvAudReadPcm((card.ai_devs[uVar1].info)->dma,pRdBuffer,u32Size,(u32)bBlock, &u64TimeStamp);
    if (MVar2 < 0)
    {
        if (MVar2 == -0xb)
            return -2;
        return -1;
    }
    return MVar2;
}

MS_S32 MHAL_AUDIO_WriteDataOut(MHAL_AUDIO_AoDev_e AoutDevId, VOID *pWrBuffer, MS_U32 u32Size, MS_BOOL bBlock)
{
    u32 uVar1;
    MS_S32 MVar2;
    u32 bBlock_00;

    bBlock_00 = (u32)bBlock;
    uVar1 = (u32)AoutDevId;
    if ((int)uVar1 >= card.num_ao_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, uVar1);
        return -1;
    }
    MVar2 = DrvAudWritePcm((card.ao_devs[uVar1].info)->dma,pWrBuffer,u32Size,bBlock_00);
    if (MVar2 < 0)
    {
        if (MVar2 == -0xb)
            return -2;
        return -1;
    }
    return MVar2;
}

MS_BOOL MHAL_AUDIO_IsPcmOutXrun(MHAL_AUDIO_AoDev_e AoutDevId)
{
    AudDmaChn_e eDmaChannel;

    if (AoutDevId >= card.num_ao_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, AoutDevId);
        return 0xff;
    }
    eDmaChannel = (card.ao_devs[AoutDevId].info)->dma;
    if (DrvAudIsXrun(eDmaChannel) != 0)
    {
        DrvAudPrepareDma(eDmaChannel);
        return 1;
    }
    return 0;
}

MS_BOOL MHAL_AUDIO_IsPcmInXrun(MHAL_AUDIO_AiDev_e AinDevId)
{
    AudDmaChn_e eDmaChannel;

    if (AinDevId >= card.num_ai_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, AinDevId);
        return 0xff;
    }
    eDmaChannel = (card.ai_devs[AinDevId].info)->dma;
    if (DrvAudIsXrun(eDmaChannel) != 0)
    {
        DrvAudPrepareDma(eDmaChannel);
        return 1;
    }
    return 0;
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

MS_S32 MHAL_AUDIO_SetGainOut(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch)
{
    u32 uVar1;
    char *pcVar2;
    int iVar4;
    int iVar5;
    int *piVar6;

    uVar1 = AoutDevId;
    if ((int)uVar1 < card.num_ao_devs)
    {
        piVar6 = (card.ao_devs[uVar1].info)->dpga_list;
        iVar5 = (card.ao_devs[uVar1].info)->num_dpga;
        if ((0 < iVar5) && (piVar6 != NULL))
        {
            iVar4 = 0;
            do
            {
                if (DrvAudDpgaSetGain(piVar6[iVar4],(S8)s16Gain,s8Ch) == 0)
                    return -1;
                iVar4 = iVar4 + 1;
            } while (iVar5 != iVar4);
            return 0;
        }
        pcVar2 = "[AUDIO ERROR]In function %s, Device Id = %d, DPGA not support !\n";
    }
    else
        pcVar2 = "[AUDIO ERROR]In function %s, Device Id = %d, Error !\n";
    CamOsPrintf(pcVar2,__FUNCTION__,uVar1);
    return -1;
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
    U16 nSel;
    u32 uVar1;
    int iVar2;
    BOOL BVar3;

    uVar1 = (u32)AinDevId;
    if ((int)uVar1 >= card.num_ai_devs)
    {
        CamOsPrintf("[AUDIO ERROR]In function %s, Device Id = %d, Error !\n", __FUNCTION__, uVar1);
    }
    else
    {
        iVar2 = (card.ai_devs[uVar1].info)->adc_sel;
        if ((u16)s16Gain >= 0x16)
        {
            CamOsPrintf("[AUDIO ERROR]%s unsupported Gain (0~21)\n", __FUNCTION__);
        }
        else if ((card.ai_devs[uVar1].info)->use_atop != 0)
        {
            if (iVar2 == 0)
            {
                BVar3 = DrvAudSetAdcGain(AUD_ADC_SEL_LINEIN,_gaMicInCombineGainTable[s16Gain][0],s8Ch);
                return -(u32)(BVar3 == 0);
            }
            if (iVar2 == 1)
            {
                nSel = _gaMicInCombineGainTable[s16Gain][1];
                BVar3 = DrvAudSetAdcGain(AUD_ADC_SEL_MICIN,_gaMicInCombineGainTable[s16Gain][0],s8Ch);
                if (BVar3 != 0)
                {
                    BVar3 = DrvAudSetMicAmpGain(nSel,s8Ch);
                    return -(u32)(BVar3 == 0);
                }
            }
        }
    }
    return -1;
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
    int src_dpga;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }
    src_dpga = card.ao_devs[dev].info->src_dpga;
    if (card.ao_devs[dev].info->use_src_dpga == TRUE)
    {
        if (!DrvAudDpgaSetGain(src_dpga, s16Gain, s8Ch))
            return MHAL_FAILURE;
        return MHAL_SUCCESS;
    }
    ERRMSG("In function %s, Device Id = %d, DPGA not support !\n", __FUNCTION__, dev);
    return MHAL_FAILURE;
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
    U8 freq, gain;

    if (dev >= card.num_ao_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }
    dma = card.ao_devs[dev].info->dma;
    freq = SineGen.u8Freq;
    gain = SineGen.u8Gain;
    bRet &= DrvAudDmaSineGen(dma, SineGen.bEnable, freq, gain);
    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_AUDIO_DmaSineGenIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_SineGenCfg_t SineGen)
{
    MS_BOOL bRet = TRUE;
    int dev = AinDevId, dma;
    U8 freq, gain;

    if (dev >= card.num_ai_devs)
    {
        ERRMSG("In function %s, Device Id = %d, Error !\n", __FUNCTION__, dev);
        return MHAL_FAILURE;
    }
    dma = card.ai_devs[dev].info->dma;
    freq = SineGen.u8Freq;
    gain = SineGen.u8Gain;
    bRet &= DrvAudDmaSineGen(dma, SineGen.bEnable, freq, gain);
    return bRet ? MHAL_SUCCESS : MHAL_FAILURE;
}

