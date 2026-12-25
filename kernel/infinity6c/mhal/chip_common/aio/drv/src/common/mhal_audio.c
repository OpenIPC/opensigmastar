#include "cam_os_wrapper.h"
#include "../../pub/mhal_audio_common.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/infinity6c/pub/hal_audio_sys.h"
#include "../../../hal/infinity6c/pub/hal_audio_types.h"
#include "../../../hal/common/hal_audio_api.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_audio_datatype.h"
#include "../../pub/mhal_audio.h"
#include "../../inc/drv_audio.h"

#define MHAL_AUDIO_DMIC_ATTACH_MAX 42

#define IS_AI_DMA(_dma) ((_dma) < E_MHAL_AI_DMA_DIRECT_A ? ((_dma) <= E_MHAL_AI_DMA_B) : ((_dma) < E_MHAL_AI_DMA_TOTAL))
#define IS_AO_DMA(_dma) ((_dma) < E_MHAL_AO_DMA_DIRECT_A ? ((_dma) <= E_MHAL_AO_DMA_B) : ((_dma) < E_MHAL_AO_DMA_TOTAL))

#define AI_DMA_TO_CHIP(_dma) (CHIP_AIO_DMA_e)((_dma) + E_CHIP_AIO_DMA_AI_START)
#define AO_DMA_TO_CHIP(_dma) (CHIP_AIO_DMA_e)((_dma) + E_CHIP_AIO_DMA_AO_START)

typedef struct
{
    MHAL_AI_IF_e eAiIf[4];
    MS_U8 nAttachedChNum;
    MS_BOOL bIsAttached;
    MS_U32 nSampleRate;
} MHAL_AI_Dma_Status_t;

typedef struct
{
    MHAL_AO_IF_e eAoIf[2];
    MS_U8 nAttachedChNum;
    MS_BOOL bIsAttached;
    MS_U32 nSampleRate;
} MHAL_AO_Dma_Status_t;

typedef struct
{
    MS_U8 anDmicChAttachedCount[6];
} MHAL_AI_DigMic_Status_t;

typedef struct
{
    MS_U8 ncAttachedCount;
} MHAL_AI_If_Ch_Status_t;

typedef struct
{
    MS_U8 ncAttachedCount;
} MHAL_AO_If_Ch_Status_t;

static inline int _MhalAudioAiAttachCore(MHAL_AI_Dma_e enAiDma, MS_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf);
static inline int _MhalAudioAoAttachCore(MHAL_AO_Dma_e enAoDma, MS_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf);
static inline int _MhalAudioAiDettachCore(MHAL_AI_Dma_e enAiDma, MS_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf);
static inline int _MhalAudioAoDettachCore(MHAL_AO_Dma_e enAoDma, MS_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf);
static inline int _MhalAudioAiConfigI2s(AI_DEV_e eAiDev, MHAL_AUDIO_I2sCfg_t *pstI2sConfig);
static inline int _MhalAudioAoConfigI2s(AO_DEV_e eAoDev, MHAL_AUDIO_I2sCfg_t *pstI2sConfig);
static inline int _MhalAudioAiIfEnableByStatus(MHAL_AI_Dma_e enAiDma, MHAL_AI_IF_e eAiIf, BOOL bEn);
static inline int _MhalAudioAoIfEnableByStatus(MHAL_AO_Dma_e enAoDma, MHAL_AO_IF_e eAoIf, BOOL bEn);
static inline int _MhalAudioAiIfToDevCh(MHAL_AI_IF_e eAiIf, AI_CH_e *peAiCh1, AI_CH_e *peAiCh2);
static int _MhalAudioAoIfToDevCh(MHAL_AO_IF_e eAoIf, AO_CH_e *peAoCh, MS_U8 *pnGetNum);
static int _MhalAudioAiCheckIfDoSettingByStatus(MHAL_AI_IF_e eAiIf, BOOL bEn, BOOL *pbIsDoSetting);
static int _MhalAudioAoCheckIfDoSettingByStatus(MHAL_AO_IF_e eAoIf, BOOL bEn, BOOL *pbIsDoSetting);
static inline int _MhalAudioAiEchoCfgByDma(MHAL_AI_Dma_e enAiDma);
static inline int _MhalAudioAiDmicSampleRateCfgByDma(MHAL_AI_Dma_e enAiDma, BOOL *pbIsDigMicNeedUpdate);
static int _MhalAudioAiDmicChNumCfg(BOOL *pbIsDigMicNeedUpdate);
static inline int _MhalAudioAiDmicStatusUpdate(MHAL_AI_IF_e eAiIf, BOOL bEn, BOOL *pbIsDigMicNeedUpdate);
static inline int _MhalAudioAiIfStatusUpdateAndAction(MHAL_AI_IF_e eAiIf, BOOL bIsAttach);
static int _MhalAudioAoIfStatusUpdateAndAction(MHAL_AO_IF_e eAoIf, BOOL bIsAttach);
static inline int _MhalAudioAiDetachDma(MHAL_AI_Dma_e enAiDma);
static inline int _MhalAudioAoDetachDma(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_Init(void *pdata);
MS_S32 MHAL_AUDIO_DeInit(void);
MS_S32 MHAL_AUDIO_AI_If_Setting(MHAL_AI_IF_e enAiIf, void *pAiSetting);
MS_S32 MHAL_AUDIO_AO_If_Setting(MHAL_AO_IF_e enAoIf, void *pAoSetting);
MS_S32 MHAL_AUDIO_AI_If_Gain(MHAL_AI_IF_e enAiIf, MS_S8 s8LeftIfGain, MS_S8 s8RightIfGain);
MS_S32 MHAL_AUDIO_AO_If_Gain(MHAL_AO_IF_e enAoIf, MS_S8 s8IfGain);
MS_S32 MHAL_AUDIO_AI_If_Mute(MHAL_AI_IF_e enAiIf, MS_BOOL bLeftEnable, MS_BOOL bRightEnable);
MS_S32 MHAL_AUDIO_AO_If_Mute(MHAL_AO_IF_e enAoIf, MS_BOOL bEnable);
MS_S32 MHAL_AUDIO_AI_Dpga_Gain(MHAL_AI_Dma_e enAiDma, MS_U8 u8ChId, MS_S8 s8Gain);
MS_S32 MHAL_AUDIO_AO_Dpga_Gain(MHAL_AO_Dma_e enAoDma, MS_U8 u8ChId, MS_S8 s8Gain, MHAL_AUDIO_GainFading_e enFading);
MS_S32 MHAL_AUDIO_AI_Dpga_Mute(MHAL_AI_Dma_e enAiDma, MS_U8 u8ChId, MS_BOOL bEnable);
MS_S32 MHAL_AUDIO_AO_Dpga_Mute(MHAL_AO_Dma_e enAoDma, MS_U8 u8ChId, MS_BOOL bEnable, MHAL_AUDIO_GainFading_e enFading);
MS_S32 MHAL_AUDIO_AI_Config(MHAL_AI_Dma_e enAiDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig);
MS_S32 MHAL_AUDIO_AO_Config(MHAL_AO_Dma_e enAoDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig);
MS_S32 MHAL_AUDIO_AI_Open(MHAL_AI_Dma_e enAiDma);
MS_S32 MHAL_AUDIO_AO_Open(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AI_Attach(MHAL_AI_Attach_t *pAiAttach);
MS_S32 MHAL_AUDIO_AO_Attach(MHAL_AO_Attach_t *pAoAttach);
MS_S32 MHAL_AUDIO_AO_Detach(MHAL_AO_Attach_t *pAoAttach);
MS_S32 MHAL_AUDIO_AI_Close(MHAL_AI_Dma_e enAiDma);
MS_S32 MHAL_AUDIO_AO_Close(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AI_Start(MHAL_AI_Dma_e enAiDma);
MS_S32 MHAL_AUDIO_AO_Start(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AI_Stop(MHAL_AI_Dma_e enAiDma);
MS_S32 MHAL_AUDIO_AO_Stop(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AI_Read_Data(MHAL_AI_Dma_e enAiDma, VOID *pRdBuffer, MS_U32 u32Size);
MS_S32 MHAL_AUDIO_AO_Write_Data(MHAL_AO_Dma_e enAoDma, VOID *pWrBuffer, MS_U32 u32Size);
MS_BOOL MHAL_AUDIO_AI_IsXrun(MHAL_AI_Dma_e enAiDma);
MS_BOOL MHAL_AUDIO_AO_IsXrun(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AI_PrepareToRestart(MHAL_AI_Dma_e enAiDma);
MS_S32 MHAL_AUDIO_AO_PrepareToRestart(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AI_GetCurrDataLen(MHAL_AI_Dma_e enAiDma, MS_U32 *len);
MS_S32 MHAL_AUDIO_AO_GetCurrDataLen(MHAL_AO_Dma_e enAoDma, MS_U32 *len);
MS_S32 MHAL_AUDIO_AO_Pause(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_AO_Resume(MHAL_AO_Dma_e enAoDma);
MS_S32 MHAL_AUDIO_SineGen_Start(MHAL_SineGen_e enSineGen, MHAL_SineGen_Cfg_t *pstSineGenConfig);
MS_S32 MHAL_AUDIO_SineGen_Stop(MHAL_SineGen_e enSineGen);
MS_S32 MHAL_AUDIO_AO_SetChannelMode(MHAL_AO_Dma_e enAoDma, MHAL_AO_ChMode_e enChMode);
MS_S32 MHAL_AUDIO_AI_GetImiStartAddr(MHAL_AI_Dma_e enAiDma, MS_U32 *Addr);
MS_S32 MHAL_AUDIO_AI_GetImiEndAddr(MHAL_AI_Dma_e enAiDma, MS_U32 *Addr);
MS_S32 MHAL_AUDIO_AI_DmaImiEnable(MS_BOOL bEnable);
MS_S32 MHAL_AUDIO_AI_DmaImiInit(MS_U64 nBufAddrOffset, MS_U32 nBufSize);
void MHAL_AUDIO_Module_Init(void);
void MHAL_AUDIO_Module_DeInit(void);

static CamOsMutex_t g_tAudInitMutex;

static volatile MS_S16 g_nInitialed;

static MHAL_AI_Dma_Status_t g_pAiDmaStatusList[7];

static MHAL_AO_Dma_Status_t g_pAoDmaStatusList[7];

static MHAL_AI_DigMic_Status_t g_pAiDigMicStatusList[1];

static MHAL_AO_If_Ch_Status_t g_pAoIfStatusList[12];

static MHAL_AI_If_Ch_Status_t g_pAiIfStatusList[78];

static int _MhalAudioAiCheckIfDoSettingByStatus(MHAL_AI_IF_e eAiIf, BOOL bEn, BOOL *pbIsDoSetting);
static int _MhalAudioAoCheckIfDoSettingByStatus(MHAL_AO_IF_e eAoIf, BOOL bEn, BOOL *pbIsDoSetting);

static inline int _MhalAudioAiAttachCore(MHAL_AI_Dma_e enAiDma, MS_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    int            ret = 0;
    U8             nDmaCh1, nDmaCh2;
    CHIP_AIO_DMA_e eAioDma;

    eAioDma = AI_DMA_TO_CHIP(enAiDma);
    nDmaCh1 = nAiDmaChSlotNum * 2;
    nDmaCh2 = nDmaCh1 + 1;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_ADC_A_0);
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_ADC_B_0);
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_DMIC_A_0);
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_DMIC_A_1);
            break;
        case E_MHAL_AI_IF_DMIC_A_2_3:
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_DMIC_A_2);
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_DMIC_A_3);
            break;
        case E_MHAL_AI_IF_DMIC_A_4_5:
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_DMIC_A_4);
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_DMIC_A_5);
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_ECHO_A_0);
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_ECHO_A_1);
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_I2S_RX_A_0);
            ret |= DrvAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_I2S_RX_A_1);
            break;
        default:
            return -1;
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static inline int _MhalAudioAoAttachCore(MHAL_AO_Dma_e enAoDma, MS_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    int            ret = 0;
    U8             nDmaCh;
    CHIP_AIO_DMA_e eAioDma;

    eAioDma = AO_DMA_TO_CHIP(enAoDma);
    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        return -1;
    }

    nDmaCh = nAoDmaChSlotNum;

    if (eAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        ret |= DrvAudSetAoPath(eAioDma, nDmaCh, E_AO_CH_DAC_A_0);
    }

    if (eAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        ret |= DrvAudSetAoPath(eAioDma, nDmaCh, E_AO_CH_DAC_B_0);
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_0)
    {
        ret |= DrvAudSetAoPath(eAioDma, nDmaCh, E_AO_CH_ECHO_A_0);
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_1)
    {
        ret |= DrvAudSetAoPath(eAioDma, nDmaCh, E_AO_CH_ECHO_A_1);
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        ret |= DrvAudSetAoPath(eAioDma, nDmaCh, E_AO_CH_I2S_TX_A_0);
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        ret |= DrvAudSetAoPath(eAioDma, nDmaCh, E_AO_CH_I2S_TX_A_1);
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static inline int _MhalAudioAiDettachCore(MHAL_AI_Dma_e enAiDma, MS_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    return 0;
}

static inline int _MhalAudioAoDettachCore(MHAL_AO_Dma_e enAoDma, MS_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    int            ret = 0;
    CHIP_AIO_DMA_e eAioDma;

    eAioDma = AO_DMA_TO_CHIP(enAoDma);
    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        return -1;
    }

    if (eAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        ret |= DrvAudDetachAo(eAioDma, E_AO_CH_DAC_A_0);
    }

    if (eAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        ret |= DrvAudDetachAo(eAioDma, E_AO_CH_DAC_B_0);
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_0)
    {
        ret |= DrvAudDetachAo(eAioDma, E_AO_CH_ECHO_A_0);
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_1)
    {
        ret |= DrvAudDetachAo(eAioDma, E_AO_CH_ECHO_A_1);
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        ret |= DrvAudDetachAo(eAioDma, E_AO_CH_I2S_TX_A_0);
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        ret |= DrvAudDetachAo(eAioDma, E_AO_CH_I2S_TX_A_1);
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static inline int _MhalAudioAiConfigI2s(AI_DEV_e eAiDev, MHAL_AUDIO_I2sCfg_t *pstI2sConfig)
{
    int            ret;
    AudI2sCfg_t    tI2sCfg;
    CHIP_AIO_I2S_e eI2s;

    switch (eAiDev)
    {
        case E_AI_DEV_I2S_RX_A:
            eI2s = E_CHIP_AIO_I2S_RX_A;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            tI2sCfg.enI2sWidth = E_AUD_BITWIDTH_16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            tI2sCfg.enI2sWidth = E_AUD_BITWIDTH_32;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enFmt)
    {
        case E_MHAL_AUDIO_I2S_FMT_I2S:
            tI2sCfg.eFormat = E_AUD_I2S_FMT_I2S;
            break;
        case E_MHAL_AUDIO_I2S_FMT_LEFT_JUSTIFY:
            tI2sCfg.eFormat = E_AUD_I2S_FMT_LEFT_JUSTIFY;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->en4WireMode)
    {
        case E_MHAL_AUDIO_4WIRE_OFF:
            tI2sCfg.eWireMode = E_AUD_I2S_WIRE_6;
            break;
        case E_MHAL_AUDIO_4WIRE_ON:
            tI2sCfg.eWireMode = E_AUD_I2S_WIRE_4;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enMck)
    {
        case E_MHAL_AUDIO_MCK_NULL:
            tI2sCfg.eMck = E_AUD_I2S_MCK_NULL;
            break;
        case E_MHAL_AUDIO_MCK_12_288M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_12_288M;
            break;
        case E_MHAL_AUDIO_MCK_16_384M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_16_384M;
            break;
        case E_MHAL_AUDIO_MCK_18_432M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_18_432M;
            break;
        case E_MHAL_AUDIO_MCK_24_576M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_24_576M;
            break;
        case E_MHAL_AUDIO_MCK_24M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_24M;
            break;
        case E_MHAL_AUDIO_MCK_48M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_48M;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            tI2sCfg.eRate = E_AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            tI2sCfg.eRate = E_AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            tI2sCfg.eRate = E_AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            tI2sCfg.eRate = E_AUD_RATE_48K;
            break;
        case E_MHAL_AUDIO_RATE_96K:
            tI2sCfg.eRate = E_AUD_RATE_96K;
            break;
        case E_MHAL_AUDIO_RATE_192K:
            tI2sCfg.eRate = E_AUD_RATE_192K;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enMode)
    {
        case E_MHAL_AUDIO_MODE_I2S_MASTER:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_SLAVE;
            break;
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_SLAVE;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enMode)
    {
        case E_MHAL_AUDIO_MODE_I2S_MASTER:
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
            if (pstI2sConfig->u16Channels != 2)
            {
                return -1;
            }
            break;
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            if (pstI2sConfig->u16Channels % 2 != 0)
            {
                return -1;
            }
            break;
        default:
            return -1;
    }

    if (pstI2sConfig->u16Channels < 1 || pstI2sConfig->u16Channels > 16)
    {
        return -1;
    }
    tI2sCfg.nChannelNum = pstI2sConfig->u16Channels;

    ret = DrvAudConfigI2s(eI2s, &tI2sCfg);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static inline int _MhalAudioAoConfigI2s(AO_DEV_e eAoDev, MHAL_AUDIO_I2sCfg_t *pstI2sConfig)
{
    int            ret;
    AudI2sCfg_t    tI2sCfg;
    CHIP_AIO_I2S_e eI2s;

    switch (eAoDev)
    {
        case E_AO_DEV_I2S_TX_A:
            eI2s = E_CHIP_AIO_I2S_TX_A;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            tI2sCfg.enI2sWidth = E_AUD_BITWIDTH_16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            tI2sCfg.enI2sWidth = E_AUD_BITWIDTH_32;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enFmt)
    {
        case E_MHAL_AUDIO_I2S_FMT_I2S:
            tI2sCfg.eFormat = E_AUD_I2S_FMT_I2S;
            break;
        case E_MHAL_AUDIO_I2S_FMT_LEFT_JUSTIFY:
            tI2sCfg.eFormat = E_AUD_I2S_FMT_LEFT_JUSTIFY;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->en4WireMode)
    {
        case E_MHAL_AUDIO_4WIRE_OFF:
            tI2sCfg.eWireMode = E_AUD_I2S_WIRE_6;
            break;
        case E_MHAL_AUDIO_4WIRE_ON:
            tI2sCfg.eWireMode = E_AUD_I2S_WIRE_4;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            tI2sCfg.eRate = E_AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            tI2sCfg.eRate = E_AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            tI2sCfg.eRate = E_AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_44K:
            tI2sCfg.eRate = E_AUD_RATE_44K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            tI2sCfg.eRate = E_AUD_RATE_48K;
            break;
        case E_MHAL_AUDIO_RATE_96K:
            tI2sCfg.eRate = E_AUD_RATE_96K;
            break;
        case E_MHAL_AUDIO_RATE_192K:
            tI2sCfg.eRate = E_AUD_RATE_192K;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->enMode)
    {
        case E_MHAL_AUDIO_MODE_I2S_MASTER:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_I2S;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_SLAVE;
            break;
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_SLAVE;
            break;
        default:
            return -1;
    }

    if (tI2sCfg.enI2sMode == E_AUD_I2S_MODE_TDM)
    {
        switch (pstI2sConfig->u16Channels)
        {
            case 4:
            case 8:
            case 16:
                break;
            default:
                return -1;
        }
    }

    if (pstI2sConfig->u16Channels % 2 != 0)
    {
        return -1;
    }
    tI2sCfg.nChannelNum = pstI2sConfig->u16Channels;

    switch (pstI2sConfig->enMck)
    {
        case E_MHAL_AUDIO_MCK_NULL:
            tI2sCfg.eMck = E_AUD_I2S_MCK_NULL;
            break;
        case E_MHAL_AUDIO_MCK_12_288M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_12_288M;
            break;
        case E_MHAL_AUDIO_MCK_16_384M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_16_384M;
            break;
        case E_MHAL_AUDIO_MCK_18_432M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_18_432M;
            break;
        case E_MHAL_AUDIO_MCK_24_576M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_24_576M;
            break;
        case E_MHAL_AUDIO_MCK_24M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_24M;
            break;
        case E_MHAL_AUDIO_MCK_48M:
            tI2sCfg.eMck = E_AUD_I2S_MCK_48M;
            break;
        default:
            return -1;
    }

    ret = DrvAudConfigI2s(eI2s, &tI2sCfg);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static inline int _MhalAudioAiIfEnableByStatus(MHAL_AI_Dma_e enAiDma, MHAL_AI_IF_e eAiIf, BOOL bEn)
{
    int  ret;
    BOOL bIsDoSetting = FALSE;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            ret = _MhalAudioAiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                return -1;
            }

            if (bIsDoSetting == TRUE)
            {
                ret = DrvAudEnableAtop(E_CHIP_AIO_ATOP_ADC_AB, bEn);
                if (ret != 0)
                {
                    return -1;
                }

                ret = DrvAudEnableAtop(E_CHIP_AIO_ATOP_ADC_AB, bEn);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_DMIC_A_2_3:
        case E_MHAL_AI_IF_DMIC_A_4_5:
            ret = _MhalAudioAiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                return -1;
            }

            if (bIsDoSetting == TRUE)
            {
                ret = DrvAudDigMicEnable(E_CHIP_AI_DMIC_A, bEn);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            ret = _MhalAudioAiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                return -1;
            }

            if (bIsDoSetting == TRUE)
            {
                ret = DrvAudEnableI2s(E_CHIP_AIO_I2S_RX_A, bEn);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        default:
            break;
    }

    return 0;
}

static inline int _MhalAudioAoIfEnableByStatus(MHAL_AO_Dma_e enAoDma, MHAL_AO_IF_e eAoIf, BOOL bEn)
{
    int          ret;
    MHAL_AO_IF_e aoIf;
    BOOL         bIsDoSetting = FALSE;

    aoIf = E_MHAL_AO_IF_DAC_A_0;
    if (eAoIf & aoIf)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(aoIf, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            return -1;
        }

        if (bIsDoSetting == TRUE)
        {
            ret = DrvAudEnableAtop(E_CHIP_AIO_ATOP_DAC_AB, bEn);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    aoIf = E_MHAL_AO_IF_DAC_B_0;
    if (eAoIf & aoIf)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(aoIf, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            return -1;
        }

        if (bIsDoSetting == TRUE)
        {
            ret = DrvAudEnableAtop(E_CHIP_AIO_ATOP_DAC_AB, bEn);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    aoIf = E_MHAL_AO_IF_I2S_TX_A_0;
    if (eAoIf & aoIf)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(aoIf, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            return -1;
        }

        if (bIsDoSetting == TRUE)
        {
            ret = DrvAudEnableI2s(E_CHIP_AIO_I2S_TX_A, bEn);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    aoIf = E_MHAL_AO_IF_I2S_TX_A_1;
    if (eAoIf & aoIf)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(aoIf, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            return -1;
        }

        if (bIsDoSetting == TRUE)
        {
            ret = DrvAudEnableI2s(E_CHIP_AIO_I2S_TX_A, bEn);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

static inline int _MhalAudioAiIfToDevCh(MHAL_AI_IF_e eAiIf, AI_CH_e *peAiCh1, AI_CH_e *peAiCh2)
{
    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            *peAiCh1 = E_AI_CH_ADC_A_0;
            *peAiCh2 = E_AI_CH_ADC_B_0;
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
            *peAiCh1 = E_AI_CH_DMIC_A_0;
            *peAiCh2 = E_AI_CH_DMIC_A_1;
            break;
        case E_MHAL_AI_IF_DMIC_A_2_3:
            *peAiCh1 = E_AI_CH_DMIC_A_2;
            *peAiCh2 = E_AI_CH_DMIC_A_3;
            break;
        case E_MHAL_AI_IF_DMIC_A_4_5:
            *peAiCh1 = E_AI_CH_DMIC_A_4;
            *peAiCh2 = E_AI_CH_DMIC_A_5;
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            *peAiCh1 = E_AI_CH_ECHO_A_0;
            *peAiCh2 = E_AI_CH_ECHO_A_1;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            *peAiCh1 = E_AI_CH_I2S_RX_A_0;
            *peAiCh2 = E_AI_CH_I2S_RX_A_1;
            break;
        default:
            return -1;
    }

    return 0;
}

static int _MhalAudioAoIfToDevCh(MHAL_AO_IF_e eAoIf, AO_CH_e *peAoCh, MS_U8 *pnGetNum)
{
    int i = 0;

    if (eAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        peAoCh[i++] = E_AO_CH_DAC_A_0;
    }

    if (eAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        peAoCh[i++] = E_AO_CH_DAC_B_0;
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_0)
    {
        peAoCh[i++] = E_AO_CH_ECHO_A_0;
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_1)
    {
        peAoCh[i++] = E_AO_CH_ECHO_A_1;
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        peAoCh[i++] = E_AO_CH_I2S_TX_A_0;
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        peAoCh[i++] = E_AO_CH_I2S_TX_A_1;
    }

    *pnGetNum = i;
    return 0;
}

static int _MhalAudioAiCheckIfDoSettingByStatus(MHAL_AI_IF_e eAiIf, BOOL bEn, BOOL *pbIsDoSetting)
{
    int     i;
    AI_CH_e eAiChStart = E_AI_CH_ADC_A_0, eAiChEnd = E_AI_CH_ADC_A_0;
    BOOL    bIsDoSetting;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            eAiChStart = E_AI_CH_ADC_A_0;
            eAiChEnd   = E_AI_CH_ADC_B_0;
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_DMIC_A_2_3:
        case E_MHAL_AI_IF_DMIC_A_4_5:
            eAiChStart = E_AI_CH_DMIC_A_0;
            eAiChEnd   = E_AI_CH_DMIC_A_5;
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            eAiChStart = E_AI_CH_ECHO_A_0;
            eAiChEnd   = E_AI_CH_ECHO_A_1;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            eAiChStart = E_AI_CH_I2S_RX_A_0;
            eAiChEnd   = E_AI_CH_I2S_RX_A_1;
            break;
        default:
            break;
    }

    bIsDoSetting = bEn ? FALSE : TRUE;
    for (i = eAiChStart; i <= eAiChEnd; i++)
    {
        if (g_pAiIfStatusList[i].ncAttachedCount != 0)
        {
            bIsDoSetting = bEn;
            break;
        }
    }

    *pbIsDoSetting = bIsDoSetting;
    return 0;
}

static int _MhalAudioAoCheckIfDoSettingByStatus(MHAL_AO_IF_e eAoIf, BOOL bEn, BOOL *pbIsDoSetting)
{
    int     i;
    AO_CH_e eAoChStart = E_AO_CH_DAC_A_0, eAoChEnd = E_AO_CH_DAC_A_0;
    BOOL    bIsDoSetting;

    switch (eAoIf)
    {
        case E_MHAL_AO_IF_DAC_A_0:
        case E_MHAL_AO_IF_DAC_B_0:
            eAoChStart = E_AO_CH_DAC_A_0;
            eAoChEnd   = E_AO_CH_DAC_B_0;
            break;
        case E_MHAL_AO_IF_ECHO_A_0:
        case E_MHAL_AO_IF_ECHO_A_1:
            eAoChStart = E_AO_CH_ECHO_A_0;
            eAoChEnd   = E_AO_CH_ECHO_A_1;
            break;
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            eAoChStart = E_AO_CH_I2S_TX_A_0;
            eAoChEnd   = E_AO_CH_I2S_TX_A_1;
            break;
        default:
            break;
    }

    bIsDoSetting = bEn ? FALSE : TRUE;
    for (i = eAoChStart; i <= eAoChEnd; i++)
    {
        if (g_pAoIfStatusList[i].ncAttachedCount != 0)
        {
            bIsDoSetting = bEn;
            break;
        }
    }

    *pbIsDoSetting = bIsDoSetting;
    return 0;
}

static inline int _MhalAudioAiEchoCfgByDma(MHAL_AI_Dma_e enAiDma)
{
    int            ret = 0;
    int            i;
    MHAL_AI_IF_e   aiIf;
    CHIP_AIO_DMA_e eAioDma;
    SrcParam_t     ptSrcParam;

    if (enAiDma > E_MHAL_AI_DMA_B)
    {
        return -1;
    }

    eAioDma                = AI_DMA_TO_CHIP(enAiDma);
    ptSrcParam.nSampleRate = DrvAudGetDmaSampleRate(eAioDma);

    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        aiIf = g_pAiDmaStatusList[enAiDma].eAiIf[i];
        if (aiIf == E_MHAL_AI_IF_ECHO_A_0_1)
        {
            ret |= DrvAudConfigSrcParam(E_AI_CH_ECHO_A_0, &ptSrcParam);
            ret |= DrvAudConfigSrcParam(E_AI_CH_ECHO_A_1, &ptSrcParam);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

static inline int _MhalAudioAiDmicSampleRateCfgByDma(MHAL_AI_Dma_e enAiDma, BOOL *pbIsDigMicNeedUpdate)
{
    int ret;
    int i;

    for (i = 0; i < E_CHIP_AI_DMIC_TOTAL; i++)
    {
        if (pbIsDigMicNeedUpdate[i] == TRUE)
        {
            ret = DrvAudConfigDigMicSampleRate((CHIP_AI_DMIC_e)i, g_pAiDmaStatusList[enAiDma].nSampleRate);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

static int _MhalAudioAiDmicChNumCfg(BOOL *pbIsDigMicNeedUpdate)
{
    int  ret;
    int  i, j;
    u8   nDmicChNum;
    BOOL bIsDoSetting;

    for (i = 0; i < E_CHIP_AI_DMIC_TOTAL; i++)
    {
        if (pbIsDigMicNeedUpdate[i] == TRUE)
        {
            nDmicChNum   = 0;
            bIsDoSetting = FALSE;

            for (j = 0; j < 6; j++)
            {
                if (g_pAiDigMicStatusList[i].anDmicChAttachedCount[j] != 0)
                {
                    nDmicChNum   = j + 1;
                    bIsDoSetting = TRUE;
                }
            }

            if (bIsDoSetting)
            {
                ret = DrvAudConfigDigMicChNum((CHIP_AI_DMIC_e)i, nDmicChNum);
                if (ret != 0)
                {
                    return -1;
                }
            }
        }
    }

    return 0;
}

static inline int _MhalAudioAiDmicStatusUpdate(MHAL_AI_IF_e eAiIf, BOOL bEn, BOOL *pbIsDigMicNeedUpdate)
{
    u8 nDmicIdx;
    u8 nChn;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_DMIC_A_2_3:
        case E_MHAL_AI_IF_DMIC_A_4_5:
            nDmicIdx = 0;
            nChn     = (eAiIf - E_MHAL_AI_IF_DMIC_A_0_1) * 2;
            break;
        default:
            return 0;
    }

    if (bEn == TRUE)
    {
        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn] < MHAL_AUDIO_DMIC_ATTACH_MAX)
        {
            g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn]++;
            if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn] < MHAL_AUDIO_DMIC_ATTACH_MAX)
            {
                g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1]++;
            }
        }
    }
    else
    {
        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn] == 0)
        {
            return -1;
        }
        g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn]--;

        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1] == 0)
        {
            return -1;
        }
        g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1]--;
    }

    pbIsDigMicNeedUpdate[nDmicIdx] = TRUE;
    return 0;
}

static inline int _MhalAudioAiIfStatusUpdateAndAction(MHAL_AI_IF_e eAiIf, BOOL bIsAttach)
{
    int     ret;
    AI_CH_e eAiCh1, eAiCh2;

    ret = _MhalAudioAiIfToDevCh(eAiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    if (bIsAttach == TRUE)
    {
        g_pAiIfStatusList[eAiCh1].ncAttachedCount++;
        g_pAiIfStatusList[eAiCh2].ncAttachedCount++;
    }
    else
    {
        if (g_pAiIfStatusList[eAiCh1].ncAttachedCount == 0 || g_pAiIfStatusList[eAiCh2].ncAttachedCount == 0)
        {
            return -1;
        }
        g_pAiIfStatusList[eAiCh1].ncAttachedCount--;
        g_pAiIfStatusList[eAiCh2].ncAttachedCount--;
    }

    return 0;
}

static int _MhalAudioAoIfStatusUpdateAndAction(MHAL_AO_IF_e eAoIf, BOOL bIsAttach)
{
    int     ret;
    int     i;
    AO_CH_e aeAoCh[16];
    MS_U8   nGetNum = 0;

    if (eAoIf == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }

    ret = _MhalAudioAoIfToDevCh(eAoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        return -1;
    }

    if (bIsAttach == TRUE)
    {
        for (i = 0; i < nGetNum; i++)
        {
            g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount++;
            switch (g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount)
            {
                case 0:
                case 1:
                    break;
                case 2:
                    ret = DrvAudAoIfMultiAttachAction(aeAoCh[i], 2);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    break;
                default:
                    return -1;
            }
        }
    }
    else
    {
        for (i = 0; i < nGetNum; i++)
        {
            g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount--;
            switch (g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount)
            {
                case 0:
                case 1:
                    ret = DrvAudAoIfMultiAttachAction(aeAoCh[i], g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    break;
                case 2:
                    break;
                default:
                    return -1;
            }
        }
    }

    return 0;
}

static inline int _MhalAudioAiDetachDma(MHAL_AI_Dma_e enAiDma)
{
    int           ret;
    int           i;
    MHAL_AI_Dma_e aiDma = enAiDma;
    MHAL_AI_IF_e  aiIf;
    BOOL          aIsDigMicNeedUpdate[E_CHIP_AI_DMIC_TOTAL] = {FALSE};

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        aiIf = g_pAiDmaStatusList[aiDma].eAiIf[i];
        if (aiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }

        if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
        {
            ret = _MhalAudioAiDettachCore(aiDma, i, aiIf);
            if (ret != 0)
            {
                return -1;
            }
        }

        ret = _MhalAudioAiDmicStatusUpdate(aiIf, FALSE, aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfStatusUpdateAndAction(aiIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfEnableByStatus(aiDma, aiIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        g_pAiDmaStatusList[aiDma].eAiIf[i] = E_MHAL_AI_IF_NONE;
    }

    g_pAiDmaStatusList[aiDma].nAttachedChNum = 0;
    g_pAiDmaStatusList[aiDma].bIsAttached    = FALSE;

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = _MhalAudioAiDmicChNumCfg(aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static inline int _MhalAudioAoDetachDma(MHAL_AO_Dma_e enAoDma)
{
    int           ret;
    int           i;
    MHAL_AO_Dma_e aoDma = enAoDma;
    MHAL_AO_IF_e  aoIf;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        aoIf = g_pAoDmaStatusList[aoDma].eAoIf[i];
        if (aoIf == E_MHAL_AO_IF_NONE)
        {
            continue;
        }

        if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
        {
            ret = _MhalAudioAoDettachCore(aoDma, i, aoIf);
            if (ret != 0)
            {
                return -1;
            }
        }

        ret = _MhalAudioAoIfStatusUpdateAndAction(aoIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAoIfEnableByStatus(aoDma, aoIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        g_pAoDmaStatusList[aoDma].eAoIf[i] = E_MHAL_AO_IF_NONE;
    }

    g_pAoDmaStatusList[aoDma].nAttachedChNum = 0;
    g_pAoDmaStatusList[aoDma].bIsAttached    = FALSE;
    return 0;
}

MS_S32 MHAL_AUDIO_Init(void *pdata)
{
    int ret;

    CamOsMutexLock(&g_tAudInitMutex);

    if (g_nInitialed == 0)
    {
        ret = DrvAudInit();
        if (ret != 0)
        {
            CamOsMutexUnlock(&g_tAudInitMutex);
            return -1;
        }
    }

    g_nInitialed++;
    CamOsMutexUnlock(&g_tAudInitMutex);
    return 0;
}

MS_S32 MHAL_AUDIO_DeInit(void)
{
    int ret;

    CamOsMutexLock(&g_tAudInitMutex);

    if (g_nInitialed == 1)
    {
        ret = DrvAudDeInit();
        if (ret != 0)
        {
            CamOsMutexUnlock(&g_tAudInitMutex);
            return -1;
        }
    }

    g_nInitialed--;
    CamOsMutexUnlock(&g_tAudInitMutex);
    return 0;
}

MS_S32 MHAL_AUDIO_AI_If_Setting(MHAL_AI_IF_e enAiIf, void *pAiSetting)
{
    int ret;

    switch (enAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_DMIC_A_2_3:
        case E_MHAL_AI_IF_DMIC_A_4_5:
        case E_MHAL_AI_IF_ECHO_A_0_1:
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            ret = _MhalAudioAiConfigI2s(E_AI_DEV_I2S_RX_A, (MHAL_AUDIO_I2sCfg_t *)pAiSetting);
            if (ret != 0)
            {
                return -1;
            }
            break;
        default:
            return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_If_Setting(MHAL_AO_IF_e enAoIf, void *pAoSetting)
{
    int ret;

    switch (enAoIf)
    {
        case E_MHAL_AO_IF_DAC_A_0:
        case E_MHAL_AO_IF_DAC_B_0:
        case E_MHAL_AO_IF_ECHO_A_0:
        case E_MHAL_AO_IF_ECHO_A_1:
            break;
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            ret = _MhalAudioAoConfigI2s(E_AO_DEV_I2S_TX_A, (MHAL_AUDIO_I2sCfg_t *)pAoSetting);
            if (ret != 0)
            {
                return -1;
            }
            break;
        default:
            return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_If_Gain(MHAL_AI_IF_e enAiIf, MS_S8 s8LeftIfGain, MS_S8 s8RightIfGain)
{
    int     ret;
    AI_CH_e eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0;

    ret = _MhalAudioAiIfToDevCh(enAiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudAiIfSetGain(eAiCh1, s8LeftIfGain);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudAiIfSetGain(eAiCh2, s8RightIfGain);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_If_Gain(MHAL_AO_IF_e enAoIf, MS_S8 s8IfGain)
{
    int     ret;
    AO_CH_e aeAoCh[16];
    MS_U8   nGetNum = 0;

    ret = _MhalAudioAoIfToDevCh(enAoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_If_Mute(MHAL_AI_IF_e enAiIf, MS_BOOL bLeftEnable, MS_BOOL bRightEnable)
{
    return 0;
}

MS_S32 MHAL_AUDIO_AO_If_Mute(MHAL_AO_IF_e enAoIf, MS_BOOL bEnable)
{
    return 0;
}

MS_S32 MHAL_AUDIO_AI_Dpga_Gain(MHAL_AI_Dma_e enAiDma, MS_U8 u8ChId, MS_S8 s8Gain)
{
    int                 ret;
    MHAL_AI_Dma_e       aiDma = enAiDma;
    MHAL_AI_IF_e        aiIf;
    MHAL_AI_DmaChSlot_e aiDmaChSlot;
    AI_CH_e             eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0, eAiCh;
    CHIP_AIO_DMA_e      eAioDma;

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        eAioDma = AI_DMA_TO_CHIP(aiDma);
    }
    else
    {
        switch (aiDma)
        {
            case E_MHAL_AI_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AI_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    aiDmaChSlot = u8ChId / 2;
    if (aiDmaChSlot >= E_MHAL_AI_DMA_CH_SLOT_TOTAL)
    {
        return -1;
    }

    aiIf = g_pAiDmaStatusList[aiDma].eAiIf[aiDmaChSlot];
    ret  = _MhalAudioAiIfToDevCh(aiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    eAiCh = (u8ChId % 2 == 0) ? eAiCh1 : eAiCh2;
    ret   = DrvAudAiSetDpgaGain(eAioDma, u8ChId, eAiCh, s8Gain);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Dpga_Gain(MHAL_AO_Dma_e enAoDma, MS_U8 u8ChId, MS_S8 s8Gain, MHAL_AUDIO_GainFading_e enFading)
{
    int                 ret;
    int                 i;
    MHAL_AO_Dma_e       aoDma = enAoDma;
    MHAL_AO_IF_e        aoIf;
    MHAL_AO_DmaChSlot_e aoDmaChSlot;
    CHIP_AIO_DMA_e      eAioDma;
    AO_CH_e             aeAoCh[16];
    MS_U8               nGetNum = 0;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    if (!g_pAoDmaStatusList[aoDma].bIsAttached)
    {
        return -1;
    }

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        eAioDma = AO_DMA_TO_CHIP(aoDma);
        if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
        {
            return -1;
        }
    }
    else
    {
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AO_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    aoDmaChSlot = u8ChId;
    if (aoDmaChSlot >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        return -1;
    }

    aoIf = g_pAoDmaStatusList[aoDma].eAoIf[aoDmaChSlot];
    ret  = _MhalAudioAoIfToDevCh(aoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nGetNum; i++)
    {
        ret = DrvAudAoSetDpgaGain(eAioDma, u8ChId, aeAoCh[i], s8Gain, enFading);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Dpga_Mute(MHAL_AI_Dma_e enAiDma, MS_U8 u8ChId, MS_BOOL bEnable)
{
    int                 ret;
    MHAL_AI_Dma_e       aiDma = enAiDma;
    MHAL_AI_IF_e        aiIf;
    MHAL_AI_DmaChSlot_e aiDmaChSlot;
    AI_CH_e             eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0, eAiCh;
    CHIP_AIO_DMA_e      eAioDma;

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        eAioDma = AI_DMA_TO_CHIP(aiDma);
    }
    else
    {
        switch (aiDma)
        {
            case E_MHAL_AI_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AI_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    aiDmaChSlot = u8ChId / 2;
    if (aiDmaChSlot >= E_MHAL_AI_DMA_CH_SLOT_TOTAL)
    {
        return -1;
    }

    aiIf = g_pAiDmaStatusList[aiDma].eAiIf[aiDmaChSlot];
    ret  = _MhalAudioAiIfToDevCh(aiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    eAiCh = (u8ChId % 2 == 0) ? eAiCh1 : eAiCh2;
    ret   = DrvAudAiSetDpgaMute(eAioDma, u8ChId, eAiCh, bEnable);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Dpga_Mute(MHAL_AO_Dma_e enAoDma, MS_U8 u8ChId, MS_BOOL bEnable, MHAL_AUDIO_GainFading_e enFading)
{
    int                 ret;
    int                 i;
    MHAL_AO_Dma_e       aoDma = enAoDma;
    MHAL_AO_IF_e        aoIf;
    MHAL_AO_DmaChSlot_e aoDmaChSlot;
    CHIP_AIO_DMA_e      eAioDma;
    AO_CH_e             aeAoCh[16];
    MS_U8               nGetNum = 0;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    if (!g_pAoDmaStatusList[aoDma].bIsAttached)
    {
        return -1;
    }

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        eAioDma = AO_DMA_TO_CHIP(aoDma);
        if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
        {
            return -1;
        }
    }
    else
    {
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AO_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    aoDmaChSlot = u8ChId;
    if (aoDmaChSlot >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        return -1;
    }

    aoIf = g_pAoDmaStatusList[aoDma].eAoIf[aoDmaChSlot];
    ret  = _MhalAudioAoIfToDevCh(aoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nGetNum; i++)
    {
        ret = DrvAudAoSetDpgaMute(eAioDma, u8ChId, aeAoCh[i], bEnable, enFading);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Config(MHAL_AI_Dma_e enAiDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    int            ret;
    DmaParam_t     tParam;
    MS_U16         nBitWidth;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    g_pAiDmaStatusList[aiDma].nSampleRate = pstDmaConfig->enRate;

    if (aiDma >= E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = DrvAudConfigSrcInputClock(pstDmaConfig->enRate);
        if (ret != 0)
        {
            return -1;
        }
        return 0;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    switch (pstDmaConfig->enWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            nBitWidth = 16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            nBitWidth = 32;
            break;
        default:
            return -1;
    }

    tParam.pDmaBuf       = pstDmaConfig->pu8DmaArea;
    tParam.nPhysDmaAddr  = pstDmaConfig->phyDmaAddr;
    tParam.nBufferSize   = pstDmaConfig->u32BufferSize;
    tParam.nChannels     = pstDmaConfig->u16Channels;
    tParam.nBitWidth     = nBitWidth;
    tParam.nSampleRate   = pstDmaConfig->enRate;
    tParam.nPeriodSize   = pstDmaConfig->u32PeriodSize;
    tParam.nInterleaved  = pstDmaConfig->bInterleaved;
    tParam.bIsOnlyEvenCh = pstDmaConfig->u8IsOnlyEvenCh;
    tParam.private       = NULL;

    switch (tParam.nChannels)
    {
        case 1:
        case 2:
        case 4:
        case 8:
        case 16:
            break;
        default:
            return -1;
    }

    ret = DrvAudMonoEnable(eAioDma, (tParam.bIsOnlyEvenCh == TRUE) ? TRUE : FALSE, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudConfigDmaParam(eAioDma, &tParam);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Config(MHAL_AO_Dma_e enAoDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    int            ret;
    DmaParam_t     tParam;
    MS_U16         nBitWidth;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    g_pAoDmaStatusList[aoDma].nSampleRate = pstDmaConfig->enRate;

    if (aoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        DrvAudDirectDmaRateSet(pstDmaConfig->enRate);
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AO_DIRECT_A;
                break;
            default:
                return -1;
        }
        DrvAudDirectDmaIsOnlyEvenCh(eAioDma, pstDmaConfig->u8IsOnlyEvenCh);
        return 0;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);
    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        return -1;
    }

    switch (pstDmaConfig->enWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            nBitWidth = 16;
            break;
        case E_MHAL_AUDIO_BITWIDTH_32:
            nBitWidth = 32;
            break;
        default:
            return -1;
    }

    tParam.pDmaBuf       = pstDmaConfig->pu8DmaArea;
    tParam.nPhysDmaAddr  = pstDmaConfig->phyDmaAddr;
    tParam.nBufferSize   = pstDmaConfig->u32BufferSize;
    tParam.nChannels     = pstDmaConfig->u16Channels;
    tParam.nBitWidth     = nBitWidth;
    tParam.nSampleRate   = pstDmaConfig->enRate;
    tParam.nPeriodSize   = pstDmaConfig->u32PeriodSize;
    tParam.nInterleaved  = pstDmaConfig->bInterleaved;
    tParam.bIsOnlyEvenCh = pstDmaConfig->u8IsOnlyEvenCh;

    if (tParam.bIsOnlyEvenCh == TRUE)
    {
        ret = DrvAudMonoEnable(eAioDma, TRUE, (pstDmaConfig->enChMode == E_MHAL_AO_CH_MODE_DOUBLE_MONO) ? TRUE : FALSE);
    }
    else
    {
        ret = DrvAudMonoEnable(eAioDma, FALSE, FALSE);
    }
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudAoSetChannelMode(eAioDma, tParam.bIsOnlyEvenCh, pstDmaConfig->enChMode);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudConfigDmaParam(eAioDma, &tParam);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Open(MHAL_AI_Dma_e enAiDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;
    MHAL_AI_IF_e   eAiIf;

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        if (aiDma > E_MHAL_AI_DMA_B)
        {
            return -1;
        }

        eAioDma = AI_DMA_TO_CHIP(aiDma);

        ret = DrvAudOpenDma(eAioDma);
        if (ret != 0)
        {
            return -1;
        }

        ret = DrvAudPrepareDma(eAioDma);
        if (ret != 0)
        {
            DrvAudCloseDma(eAioDma);
            return -1;
        }
    }
    else
    {
        if (aiDma >= E_MHAL_AI_DMA_TOTAL)
        {
            return -1;
        }

        eAiIf = g_pAiDmaStatusList[aiDma].eAiIf[0];
        ret   = DrvAudAiSetIfSampleRate(eAiIf, g_pAiDmaStatusList[aiDma].nSampleRate);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Open(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;
    MHAL_AO_IF_e   eAoIf;

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        if (aoDma > E_MHAL_AO_DMA_B)
        {
            return -1;
        }

        eAioDma = AO_DMA_TO_CHIP(aoDma);

        ret = DrvAudOpenDma(eAioDma);
        if (ret != 0)
        {
            return -1;
        }

        ret = DrvAudPrepareDma(eAioDma);
        if (ret != 0)
        {
            DrvAudCloseDma(eAioDma);
            return -1;
        }
    }
    else
    {
        if (aoDma >= E_MHAL_AO_DMA_TOTAL)
        {
            return -1;
        }

        eAoIf = g_pAoDmaStatusList[aoDma].eAoIf[0];
        ret   = DrvAudAoSetIfSampleRate(eAoIf, g_pAoDmaStatusList[aoDma].nSampleRate);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Attach(MHAL_AI_Attach_t *pAiAttach)
{
    int           ret;
    int           i;
    MHAL_AI_Dma_e aiDma;
    MHAL_AI_IF_e  aiIf;
    BOOL          aIsDigMicNeedUpdate[E_CHIP_AI_DMIC_TOTAL] = {FALSE};
    AI_ATTACH_t   aiAttach;

    aiDma = pAiAttach->enAiDma;

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        aiIf = pAiAttach->aenAiIf[i];
        if (aiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }

        if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
        {
            ret = _MhalAudioAiAttachCore(aiDma, i, aiIf);
            if (ret != 0)
            {
                return -1;
            }
        }

        ret = _MhalAudioAiDmicStatusUpdate(aiIf, TRUE, aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiDmicSampleRateCfgByDma(aiDma, aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiDmicChNumCfg(aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfStatusUpdateAndAction(aiIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfEnableByStatus(aiDma, aiIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        g_pAiDmaStatusList[aiDma].nAttachedChNum = (i + 1) * 2;
        g_pAiDmaStatusList[aiDma].bIsAttached    = TRUE;
        g_pAiDmaStatusList[aiDma].eAiIf[i]       = aiIf;
    }

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = _MhalAudioAiEchoCfgByDma(aiDma);
        if (ret != 0)
        {
            return -1;
        }

        aiAttach.enAiDma = aiDma;
        for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
        {
            aiAttach.eAiIf[i] = g_pAiDmaStatusList[aiDma].eAiIf[i];
        }

        ret = DrvAudAiSetClkRefAndMch(&aiAttach);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Attach(MHAL_AO_Attach_t *pAoAttach)
{
    int           ret;
    int           i;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;
    MS_U8         nAoDmaCh;
    AO_ATTACH_t   aoAttach;

    aoDma = pAoAttach->enAoDma;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    nAoDmaCh = pAoAttach->nAoDmaCh;
    aoIf     = pAoAttach->enAoIf & ~g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh];

    if (aoIf != E_MHAL_AO_IF_NONE)
    {
        if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
        {
            ret = _MhalAudioAoAttachCore(aoDma, nAoDmaCh, aoIf);
            if (ret != 0)
            {
                return -1;
            }
        }

        ret = _MhalAudioAoIfStatusUpdateAndAction(aoIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAoIfEnableByStatus(aoDma, aoIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        if (g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh] == E_MHAL_AO_IF_NONE)
        {
            g_pAoDmaStatusList[aoDma].nAttachedChNum++;
            g_pAoDmaStatusList[aoDma].bIsAttached = TRUE;
        }
        g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh] |= aoIf;
    }

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        aoAttach.enAoDma = aoDma;
        for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
        {
            aoAttach.eAoIf[i] = g_pAoDmaStatusList[aoDma].eAoIf[i];
        }

        ret = DrvAudAoSetClkRef(&aoAttach);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Detach(MHAL_AO_Attach_t *pAoAttach)
{
    int           ret;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;
    MS_U8         nAoDmaCh;
    int           bSetting = FALSE;
    int           i;
    AO_ATTACH_t   aoAttach;

    aoDma = pAoAttach->enAoDma;

    switch (aoDma)
    {
        case E_MHAL_AO_DMA_C:
        case E_MHAL_AO_DMA_D:
        case E_MHAL_AO_DMA_E:
            return -1;
        default:
            break;
    }

    nAoDmaCh = pAoAttach->nAoDmaCh;
    aoIf     = pAoAttach->enAoIf & g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh];

    if (aoIf == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        ret = _MhalAudioAoDettachCore(aoDma, nAoDmaCh, aoIf);
        if (ret != 0)
        {
            return -1;
        }
    }

    ret = _MhalAudioAoIfStatusUpdateAndAction(aoIf, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    ret = _MhalAudioAoIfEnableByStatus(aoDma, aoIf, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh] &= ~aoIf;
    if (g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh] == E_MHAL_AO_IF_NONE)
    {
        if (g_pAoDmaStatusList[aoDma].nAttachedChNum == 0)
        {
            return -1;
        }

        g_pAoDmaStatusList[aoDma].nAttachedChNum--;
        if (g_pAoDmaStatusList[aoDma].nAttachedChNum == 0)
        {
            g_pAoDmaStatusList[aoDma].bIsAttached = FALSE;
        }
    }

    aoAttach.enAoDma = aoDma;
    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        aoAttach.eAoIf[i] = aoIf;
    }

    _MhalAudioAoCheckIfDoSettingByStatus(aoIf, FALSE, (BOOL *)&bSetting);
    if (bSetting)
    {
        DrvAudAoSetClkUnRef(&aoAttach);
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Close(MHAL_AI_Dma_e enAiDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        if (aiDma > E_MHAL_AI_DMA_B)
        {
            return -1;
        }

        eAioDma = AI_DMA_TO_CHIP(aiDma);

        ret = DrvAudCloseDma(eAioDma);
        if (ret != 0)
        {
            return -1;
        }
    }
    else if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    ret = _MhalAudioAiDetachDma(aiDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Close(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        if (aoDma > E_MHAL_AO_DMA_B)
        {
            return -1;
        }

        eAioDma = AO_DMA_TO_CHIP(aoDma);

        ret = DrvAudCloseDma(eAioDma);
        if (ret != 0)
        {
            return -1;
        }
    }
    else if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    ret = _MhalAudioAoDetachDma(aoDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Start(MHAL_AI_Dma_e enAiDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        eAioDma = AI_DMA_TO_CHIP(aiDma);
    }
    else
    {
        switch (aiDma)
        {
            case E_MHAL_AI_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AI_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    ret = DrvAudStartDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Start(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        eAioDma = AO_DMA_TO_CHIP(aoDma);
        if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
        {
            return -1;
        }
    }
    else
    {
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AO_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    ret = DrvAudStartDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Stop(MHAL_AI_Dma_e enAiDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (!IS_AI_DMA(aiDma))
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        eAioDma = AI_DMA_TO_CHIP(aiDma);
    }
    else
    {
        switch (aiDma)
        {
            case E_MHAL_AI_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AI_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    ret = DrvAudStopDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Stop(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (!IS_AO_DMA(aoDma))
    {
        return -1;
    }

    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        eAioDma = AO_DMA_TO_CHIP(aoDma);
        if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
        {
            return -1;
        }
    }
    else
    {
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_DIRECT_A:
                eAioDma = E_CHIP_AIO_DMA_AO_DIRECT_A;
                break;
            default:
                return -1;
        }
    }

    ret = DrvAudStopDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_Read_Data(MHAL_AI_Dma_e enAiDma, VOID *pRdBuffer, MS_U32 u32Size)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;
    MS_S32         s32Err;

    if (aiDma > E_MHAL_AI_DMA_B)
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    s32Err = DrvAudReadPcm(eAioDma, pRdBuffer, u32Size);
    if (s32Err < 0)
    {
        if (s32Err == -EAGAIN)
        {
            return -2;
        }
        return -1;
    }

    return s32Err;
}

MS_S32 MHAL_AUDIO_AO_Write_Data(MHAL_AO_Dma_e enAoDma, VOID *pWrBuffer, MS_U32 u32Size)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;
    MS_S32         s32Err;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    s32Err = DrvAudWritePcm(eAioDma, pWrBuffer, u32Size);
    if (s32Err < 0)
    {
        if (s32Err == -EAGAIN)
        {
            return -2;
        }
        return -1;
    }

    return s32Err;
}

MS_BOOL MHAL_AUDIO_AI_IsXrun(MHAL_AI_Dma_e enAiDma)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (aiDma > E_MHAL_AI_DMA_B)
    {
        return FALSE;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return FALSE;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    if (DrvAudIsXrun(eAioDma))
    {
        DrvAudPrepareDma(eAioDma);
        return TRUE;
    }

    return FALSE;
}

MS_BOOL MHAL_AUDIO_AO_IsXrun(MHAL_AO_Dma_e enAoDma)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return FALSE;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    if (DrvAudIsXrun(eAioDma))
    {
        DrvAudPrepareDma(eAioDma);
        return TRUE;
    }

    return FALSE;
}

MS_S32 MHAL_AUDIO_AI_PrepareToRestart(MHAL_AI_Dma_e enAiDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (aiDma > E_MHAL_AI_DMA_B)
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    ret = DrvAudStopDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudPrepareDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_PrepareToRestart(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    ret = DrvAudStopDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudPrepareDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_GetCurrDataLen(MHAL_AI_Dma_e enAiDma, MS_U32 *len)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (aiDma > E_MHAL_AI_DMA_B)
    {
        return -1;
    }

    if (!g_pAiDmaStatusList[aiDma].bIsAttached)
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    ret = DrvAudGetBufCurrDataLen(eAioDma, len);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_GetCurrDataLen(MHAL_AO_Dma_e enAoDma, MS_U32 *len)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    ret = DrvAudGetBufCurrDataLen(eAioDma, len);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Pause(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return -1;
    }

    if (!g_pAoDmaStatusList[aoDma].bIsAttached)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    ret = DrvAudPauseDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AO_Resume(MHAL_AO_Dma_e enAoDma)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return -1;
    }

    if (!g_pAoDmaStatusList[aoDma].bIsAttached)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    ret = DrvAudResumeDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_SineGen_Start(MHAL_SineGen_e enSineGen, MHAL_SineGen_Cfg_t *pstSineGenConfig)
{
    return 0;
}

MS_S32 MHAL_AUDIO_SineGen_Stop(MHAL_SineGen_e enSineGen)
{
    return 0;
}

MS_S32 MHAL_AUDIO_AO_SetChannelMode(MHAL_AO_Dma_e enAoDma, MHAL_AO_ChMode_e enChMode)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma = enAoDma;

    if (aoDma > E_MHAL_AO_DMA_B)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(aoDma);

    ret = DrvAudAoSetChannelModeDynamic(eAioDma, enChMode);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_GetImiStartAddr(MHAL_AI_Dma_e enAiDma, MS_U32 *Addr)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (aiDma > E_MHAL_AI_DMA_B)
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    ret = DrvAudGetImiWaddrStart(eAioDma, Addr);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_GetImiEndAddr(MHAL_AI_Dma_e enAiDma, MS_U32 *Addr)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma = enAiDma;

    if (aiDma > E_MHAL_AI_DMA_B)
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(aiDma);

    ret = DrvAudGetImiWaddrEnd(eAioDma, Addr);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_DmaImiEnable(MS_BOOL bEnable)
{
    int            ret;
    CHIP_AIO_DMA_e eAioDma = E_CHIP_AIO_DMA_AI_B;

    ret = DrvAudDmaImiEnable(eAioDma, bEnable);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_AUDIO_AI_DmaImiInit(MS_U64 nBufAddrOffset, MS_U32 nBufSize)
{
    int ret;

    ret = DrvAudDmaImiInit(nBufAddrOffset, nBufSize);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

void MHAL_AUDIO_Module_Init(void)
{
    CamOsMutexInit(&g_tAudInitMutex);
}

void MHAL_AUDIO_Module_DeInit(void)
{
    CamOsMutexDestroy(&g_tAudInitMutex);
}
