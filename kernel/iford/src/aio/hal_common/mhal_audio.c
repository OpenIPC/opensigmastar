#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "iford/hal_audio_sys.h"
#include "iford/hal_audio_types.h"
#include "mhal_audio_datatype.h"
#include "hal_audio_api.h"
#include "mhal_audio.h"
#include "drv_audio.h"
#include "drv_audio_api.h"
#include "drv_audio_pri.h"

#define PCM_STATUS_SETUP   0x02
#define PCM_STATUS_OPEN    0x04
#define PCM_STATUS_RUNNING 0x10

#define AO_DEV_I2S_TX_A 6
#define DMIC_ATTACH_MAX 14
#define AO_CH_MAX       8

#define AI_DMA_TO_CHIP(_dma) ((CHIP_AIO_DMA_e)((_dma) < E_MHAL_AI_DMA_DIRECT_A ? (_dma) : (_dma) + 2))
#define AO_DMA_TO_CHIP(_dma) \
    ((CHIP_AIO_DMA_e)((_dma) >= E_MHAL_AO_DMA_DIRECT_A ? (_dma) + E_CHIP_AIO_DMA_AO_START + 2 : (_dma) + E_CHIP_AIO_DMA_AO_START))

#define AI_DMA_IS_ATTACHED(_dma) ((_dma) < E_MHAL_AI_DMA_TOTAL && g_pAiDmaStatusList[(_dma)].bIsAttached)
#define AO_DMA_IS_ATTACHED(_dma) ((_dma) < E_MHAL_AO_DMA_TOTAL && g_pAoDmaStatusList[(_dma)].bIsAttached)

typedef struct
{
    MHAL_AI_IF_e eAiIf[E_MHAL_AI_DMA_CH_SLOT_TOTAL];
    MI_U8        nAttachedChNum;
    MI_BOOL      bIsAttached;
    MI_U32       nSampleRate;
} MHAL_AI_Dma_Status_t;

typedef struct
{
    MHAL_AO_IF_e eAoIf[E_MHAL_AO_DMA_CH_SLOT_TOTAL];
    MI_U8        nAttachedChNum;
    MI_BOOL      bIsAttached;
    MI_U32       nSampleRate;
} MHAL_AO_Dma_Status_t;

typedef struct
{
    MI_U32 anDmicChAttachedCount[2];
} MHAL_AI_DigMic_Status_t;

typedef struct
{
    MI_U8 ncAttachedCount;
} MHAL_AO_If_Ch_Status_t;

typedef struct
{
    MI_U8 ncAttachedCount;
} MHAL_AI_If_Ch_Status_t;

typedef struct
{
    MHAL_AI_IF_e eAiIf;
    MHAL_AO_IF_e eAoIf[2];
} MHAL_Direct_Attach_t;

extern PcmRuntimeData_t g_aRuntimeData[E_CHIP_AIO_DMA_TOTAL];

static CamOsMutex_t    g_tAudInitMutex;
static volatile MI_S16 g_nInitialed;
static volatile MI_S16 g_nModuleInitialed;

static MHAL_AI_Dma_Status_t    g_pAiDmaStatusList[E_MHAL_AI_DMA_TOTAL];
static MHAL_AO_Dma_Status_t    g_pAoDmaStatusList[E_MHAL_AO_DMA_TOTAL];
static MHAL_AI_DigMic_Status_t g_pAiDigMicStatusList[1];
static MHAL_AO_If_Ch_Status_t  g_pAoIfStatusList[E_AO_CH_TOTAL];
static MHAL_AI_If_Ch_Status_t  g_pAiIfStatusList[E_AI_CH_TOTAL];
static MI_U8                   MHAL_IsSuspend;

static MI_S32 _MhalAudioAiIfToDevCh(MHAL_AI_IF_e eAiIf, AI_CH_e *peAiCh1, AI_CH_e *peAiCh2)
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
        case E_MHAL_AI_IF_ECHO_A_0_1:
            *peAiCh1 = E_AI_CH_ECHO_A_0;
            *peAiCh2 = E_AI_CH_ECHO_A_1;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            *peAiCh1 = E_AI_CH_I2S_RX_A_0;
            *peAiCh2 = E_AI_CH_I2S_RX_A_1;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
            *peAiCh1 = E_AI_CH_I2S_RX_A_2;
            *peAiCh2 = E_AI_CH_I2S_RX_A_3;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
            *peAiCh1 = E_AI_CH_I2S_RX_A_4;
            *peAiCh2 = E_AI_CH_I2S_RX_A_5;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
            *peAiCh1 = E_AI_CH_I2S_RX_A_6;
            *peAiCh2 = E_AI_CH_I2S_RX_A_7;
            break;
        default:
            return -1;
    }

    return 0;
}

static int _AoIfToDevCh(MHAL_AO_IF_e eAoIf, MHAL_AO_IF_e eAoBit, AO_CH_e *peAoCh, int *pIndex, AO_CH_e eAoCh)
{
    if (eAoIf & eAoBit)
    {
        if (*pIndex >= AO_CH_MAX)
        {
            return -1;
        }
        peAoCh[*pIndex] = eAoCh;
        *pIndex += 1;
    }

    return 0;
}

static MI_S32 _MhalAudioAoIfToDevCh(MHAL_AO_IF_e eAoIf, AO_CH_e *peAoCh, MI_U8 *pnGetNum)
{
    int ret    = 0;
    int nIndex = 0;

    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_DAC_A_0, peAoCh, &nIndex, E_AO_CH_DAC_A_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_DAC_B_0, peAoCh, &nIndex, E_AO_CH_DAC_B_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_DAC_C_0, peAoCh, &nIndex, E_AO_CH_DAC_C_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_DAC_D_0, peAoCh, &nIndex, E_AO_CH_DAC_D_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_HDMI_A_0, peAoCh, &nIndex, E_AO_CH_HDMI_A_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_HDMI_A_1, peAoCh, &nIndex, E_AO_CH_HDMI_A_1);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_ECHO_A_0, peAoCh, &nIndex, E_AO_CH_ECHO_A_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_ECHO_A_1, peAoCh, &nIndex, E_AO_CH_ECHO_A_1);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_I2S_TX_A_0, peAoCh, &nIndex, E_AO_CH_I2S_TX_A_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_I2S_TX_A_1, peAoCh, &nIndex, E_AO_CH_I2S_TX_A_1);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_I2S_TX_B_0, peAoCh, &nIndex, E_AO_CH_I2S_TX_B_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_I2S_TX_B_1, peAoCh, &nIndex, E_AO_CH_I2S_TX_B_1);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_SPDIF_TX_A_0, peAoCh, &nIndex, E_AO_CH_SPDIF_TX_A_0);
    ret |= _AoIfToDevCh(eAoIf, E_MHAL_AO_IF_SPDIF_TX_A_1, peAoCh, &nIndex, E_AO_CH_SPDIF_TX_A_1);
    *pnGetNum = nIndex;

    return ret;
}

static MI_S32 _MhalAudioAiAttachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    MI_S32         ret = 0;
    MI_U8          nDmaCh1, nDmaCh2;
    CHIP_AIO_DMA_e eAioDma = (CHIP_AIO_DMA_e)enAiDma;

    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        return -1;
    }

    nDmaCh1 = nAiDmaChSlotNum * 2;
    nDmaCh2 = nAiDmaChSlotNum * 2 + 1;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_ADC_A_0);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_ADC_B_0);
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_DMIC_A_0);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_DMIC_A_1);
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_ECHO_A_0);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_ECHO_A_1);
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_I2S_RX_A_0);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_I2S_RX_A_1);
            break;
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_I2S_RX_A_2);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_I2S_RX_A_3);
            break;
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_I2S_RX_A_4);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_I2S_RX_A_5);
            break;
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
            ret |= HalAudSetAiPath(eAioDma, nDmaCh1, E_AI_CH_I2S_RX_A_6);
            ret |= HalAudSetAiPath(eAioDma, nDmaCh2, E_AI_CH_I2S_RX_A_7);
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

static MI_S32 _MhalAudioAoAttachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf, MI_BOOL nUseSrc)
{
    MI_S32         ret     = 0;
    CHIP_AIO_DMA_e eAioDma = enAoDma + E_CHIP_AIO_DMA_AO_START;

    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        return -1;
    }

    if (eAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        ret |= HalAudSetAoPath(eAioDma, nAoDmaChSlotNum, E_AO_CH_DAC_A_0, nUseSrc);
    }

    if (eAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        ret |= HalAudSetAoPath(eAioDma, nAoDmaChSlotNum, E_AO_CH_DAC_B_0, nUseSrc);
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_0)
    {
        ret |= HalAudSetAoPath(eAioDma, nAoDmaChSlotNum, E_AO_CH_ECHO_A_0, nUseSrc);
    }

    if (eAoIf & E_MHAL_AO_IF_ECHO_A_1)
    {
        ret |= HalAudSetAoPath(eAioDma, nAoDmaChSlotNum, E_AO_CH_ECHO_A_1, nUseSrc);
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        ret |= HalAudSetAoPath(eAioDma, nAoDmaChSlotNum, E_AO_CH_I2S_TX_A_0, nUseSrc);
    }

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        ret |= HalAudSetAoPath(eAioDma, nAoDmaChSlotNum, E_AO_CH_I2S_TX_A_1, nUseSrc);
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MhalAudioAiDettachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    return 0;
}

static MI_S32 _MhalAudioAoDettachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    return 0;
}

static MI_S32 _MhalAudioDirectAttachCore(MHAL_Direct_Attach_t *pDirectAttach)
{
    MI_S32  ret;
    AI_CH_e eAiCh1;
    AI_CH_e eAiCh2;
    AO_CH_e aeAoCh0[AO_CH_MAX];
    AO_CH_e aeAoCh1[AO_CH_MAX];
    MI_U8   nAoChNum0 = 0;
    MI_U8   nAoChNum1 = 0;
    int     i;

    ret = _MhalAudioAiIfToDevCh(pDirectAttach->eAiIf, &eAiCh1, &eAiCh2);
    ret |= _MhalAudioAoIfToDevCh(pDirectAttach->eAoIf[0], aeAoCh0, &nAoChNum0);
    ret |= _MhalAudioAoIfToDevCh(pDirectAttach->eAoIf[1], aeAoCh1, &nAoChNum1);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nAoChNum0; i++)
    {
        ret = HalAudSetDirectPath(eAiCh1, aeAoCh0[i]);
        if (ret != 0)
        {
            return -1;
        }
    }

    for (i = 0; i < nAoChNum1; i++)
    {
        ret = HalAudSetDirectPath(eAiCh2, aeAoCh1[i]);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 _MhalAudioDirectDettachCore(MHAL_Direct_Attach_t *pDirectAttach)
{
    MI_S32  ret;
    AO_CH_e aeAoCh0[AO_CH_MAX];
    AO_CH_e aeAoCh1[AO_CH_MAX];
    MI_U8   nAoChNum0 = 0;
    MI_U8   nAoChNum1 = 0;
    int     i;

    ret = _MhalAudioAoIfToDevCh(pDirectAttach->eAoIf[0], aeAoCh0, &nAoChNum0);
    ret |= _MhalAudioAoIfToDevCh(pDirectAttach->eAoIf[1], aeAoCh1, &nAoChNum1);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nAoChNum0; i++)
    {
        ret = HalAudAoDetach(E_CHIP_AIO_DMA_AO_DIRECT_A, aeAoCh0[i]);
        if (ret != 0)
        {
            return -1;
        }
    }

    for (i = 0; i < nAoChNum1; i++)
    {
        ret = HalAudAoDetach(E_CHIP_AIO_DMA_AO_DIRECT_A, aeAoCh1[i]);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 _MhalAudioAiDirectAttachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    MI_S32               ret;
    MHAL_Direct_Attach_t tDirectAttach;
    MHAL_AI_IF_e         eDirectAiIf;
    MHAL_AO_IF_e         eDirectAoIf0;
    MHAL_AO_IF_e         eDirectAoIf1;

    if (enAiDma < E_MHAL_AI_DMA_DIRECT_A || nAiDmaChSlotNum != E_MHAL_AI_DMA_CH_SLOT_0_1)
    {
        return -1;
    }

    switch (enAiDma)
    {
        case E_MHAL_AI_DMA_DIRECT_A:
        case E_MHAL_AI_DMA_DIRECT_B:
            eDirectAiIf  = eAiIf;
            eDirectAoIf0 = g_pAoDmaStatusList[enAiDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
            eDirectAoIf1 = g_pAoDmaStatusList[enAiDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
            break;
        default:
            return -1;
    }

    if (eDirectAiIf == E_MHAL_AI_IF_NONE || eDirectAoIf0 == E_MHAL_AO_IF_NONE || eDirectAoIf1 == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }

    tDirectAttach.eAiIf    = eDirectAiIf;
    tDirectAttach.eAoIf[0] = eDirectAoIf0;
    tDirectAttach.eAoIf[1] = eDirectAoIf1;

    ret = _MhalAudioDirectAttachCore(&tDirectAttach);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MhalAudioAoDirectAttachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    MI_S32               ret;
    MHAL_Direct_Attach_t tDirectAttach;
    MHAL_AI_IF_e         eDirectAiIf;
    MHAL_AO_IF_e         eDirectAoIf0;
    MHAL_AO_IF_e         eDirectAoIf1;

    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A || nAoDmaChSlotNum > E_MHAL_AO_DMA_CH_SLOT_1)
    {
        return -1;
    }

    switch (enAoDma)
    {
        case E_MHAL_AO_DMA_DIRECT_A:
        case E_MHAL_AO_DMA_DIRECT_B:
            eDirectAiIf = g_pAiDmaStatusList[enAoDma].eAiIf[E_MHAL_AI_DMA_CH_SLOT_0_1];
            if (nAoDmaChSlotNum == E_MHAL_AO_DMA_CH_SLOT_0)
            {
                eDirectAoIf0 = eAoIf;
                eDirectAoIf1 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
            }
            else
            {
                eDirectAoIf0 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
                eDirectAoIf1 = eAoIf;
            }
            break;
        default:
            return -1;
    }

    if (eDirectAiIf == E_MHAL_AI_IF_NONE || eDirectAoIf0 == E_MHAL_AO_IF_NONE || eDirectAoIf1 == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }

    tDirectAttach.eAiIf    = eDirectAiIf;
    tDirectAttach.eAoIf[0] = eDirectAoIf0;
    tDirectAttach.eAoIf[1] = eDirectAoIf1;

    ret = _MhalAudioDirectAttachCore(&tDirectAttach);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MhalAudioAiDirectDettachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    MI_S32               ret;
    MHAL_Direct_Attach_t tDirectAttach;
    MHAL_AI_IF_e         eDirectAiIf;
    MHAL_AO_IF_e         eDirectAoIf0;
    MHAL_AO_IF_e         eDirectAoIf1;

    if (enAiDma < E_MHAL_AI_DMA_DIRECT_A || nAiDmaChSlotNum != E_MHAL_AI_DMA_CH_SLOT_0_1)
    {
        return -1;
    }

    switch (enAiDma)
    {
        case E_MHAL_AI_DMA_DIRECT_A:
        case E_MHAL_AI_DMA_DIRECT_B:
            eDirectAiIf  = eAiIf;
            eDirectAoIf0 = g_pAoDmaStatusList[enAiDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
            eDirectAoIf1 = g_pAoDmaStatusList[enAiDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
            break;
        default:
            return -1;
    }

    tDirectAttach.eAiIf    = eDirectAiIf;
    tDirectAttach.eAoIf[0] = eDirectAoIf0;
    tDirectAttach.eAoIf[1] = eDirectAoIf1;

    ret = _MhalAudioDirectDettachCore(&tDirectAttach);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MhalAudioAoDirectDettachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    MI_S32               ret;
    MHAL_Direct_Attach_t tDirectAttach;
    MHAL_AI_IF_e         eDirectAiIf;
    MHAL_AO_IF_e         eDirectAoIf0;
    MHAL_AO_IF_e         eDirectAoIf1;

    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A || nAoDmaChSlotNum > E_MHAL_AO_DMA_CH_SLOT_1)
    {
        return -1;
    }

    switch (enAoDma)
    {
        case E_MHAL_AO_DMA_DIRECT_A:
        case E_MHAL_AO_DMA_DIRECT_B:
            eDirectAiIf = g_pAiDmaStatusList[enAoDma].eAiIf[E_MHAL_AI_DMA_CH_SLOT_0_1];
            if (nAoDmaChSlotNum == E_MHAL_AO_DMA_CH_SLOT_0)
            {
                eDirectAoIf0 = eAoIf;
                eDirectAoIf1 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
            }
            else
            {
                eDirectAoIf0 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
                eDirectAoIf1 = eAoIf;
            }
            break;
        default:
            return -1;
    }

    tDirectAttach.eAiIf    = eDirectAiIf;
    tDirectAttach.eAoIf[0] = eDirectAoIf0;
    tDirectAttach.eAoIf[1] = eDirectAoIf1;

    ret = _MhalAudioDirectDettachCore(&tDirectAttach);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MhalAudioConfigI2s(MI_U8 u8AioDev, MHAL_AUDIO_I2sCfg_t *pstI2sConfig, MI_BOOL bIsAiDev)
{
    MI_S32         ret;
    AudI2sCfg_t    tI2sCfg;
    CHIP_AIO_I2S_e eI2s;

    if (bIsAiDev)
    {
        if (u8AioDev >= E_AI_DEV_I2S_RX_A && u8AioDev <= E_AI_DEV_I2S_RX_B)
        {
            eI2s = E_CHIP_AIO_I2S_RX_A;
        }
        else
        {
            return -1;
        }
    }
    else
    {
        eI2s = (CHIP_AIO_I2S_e)(u8AioDev - AO_DEV_I2S_TX_A + E_CHIP_AIO_I2S_TX_A);
    }

    tI2sCfg.enI2sWidth = (AudBitWidth_e)pstI2sConfig->enWidth;
    tI2sCfg.eFormat    = (AudI2sFmt_e)pstI2sConfig->enFmt;
    tI2sCfg.eWireMode  = (AudWireMode_e)pstI2sConfig->en4WireMode;
    tI2sCfg.eMck       = (AudI2sMck_e)pstI2sConfig->enMck;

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
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_MASTER;
            break;
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_SLAVE;
            break;
        default:
            return -1;
    }

    switch (pstI2sConfig->u16Channels)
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

    if ((pstI2sConfig->u16Channels % 2) != 0 && pstI2sConfig->u16Channels != 1)
    {
        return -1;
    }
    tI2sCfg.nChannelNum = pstI2sConfig->u16Channels;
    tI2sCfg.bDetailNeed = pstI2sConfig->bDetailNeed;
    tI2sCfg.bWsFmt      = pstI2sConfig->bWsFmt;
    tI2sCfg.bWsInv      = pstI2sConfig->bWsInv;
    tI2sCfg.nWsWidth    = pstI2sConfig->nWsWidth;
    tI2sCfg.bBckInv     = pstI2sConfig->bBckInv;
    tI2sCfg.nShortFF    = pstI2sConfig->nShortFF;

    ret = DrvAudConfigI2s(eI2s, &tI2sCfg);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MhalAudioAiCheckIfDoSettingByStatus(MHAL_AI_IF_e eAiIf, MI_BOOL bEn, MI_BOOL *pbIsDoSetting)
{
    MI_U32  nStart, nEnd, i;
    MI_BOOL bIsDoSetting = bEn;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            nStart = E_AI_CH_ADC_A_0;
            nEnd   = E_AI_CH_ADC_B_0;
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
            nStart = E_AI_CH_DMIC_A_0;
            nEnd   = E_AI_CH_DMIC_A_1;
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            nStart = E_AI_CH_ECHO_A_0;
            nEnd   = E_AI_CH_ECHO_A_1;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
            nStart = E_AI_CH_I2S_RX_A_0;
            nEnd   = E_AI_CH_I2S_RX_A_7;
            break;
        default:
            nStart = 0;
            nEnd   = 0;
            break;
    }

    if (bEn)
    {
        for (i = nStart; i <= nEnd; i++)
        {
            if (g_pAiIfStatusList[i].ncAttachedCount != 0)
            {
                goto out;
            }
        }
        bIsDoSetting = FALSE;
    }
    else
    {
        for (i = nStart; i <= nEnd; i++)
        {
            if (g_pAiIfStatusList[i].ncAttachedCount != 0)
            {
                goto out;
            }
        }
        bIsDoSetting = TRUE;
    }

out:
    *pbIsDoSetting = bIsDoSetting;
    return 0;
}

static MI_S32 _MhalAudioAoCheckIfDoSettingByStatus(MHAL_AO_IF_e eAoIf, MI_BOOL bEn, MI_BOOL *pbIsDoSetting)
{
    MI_U32  nStart, nEnd, i;
    MI_BOOL bIsDoSetting = bEn;

    switch (eAoIf)
    {
        case E_MHAL_AO_IF_DAC_A_0:
        case E_MHAL_AO_IF_DAC_B_0:
            nStart = E_AO_CH_DAC_A_0;
            nEnd   = E_AO_CH_DAC_B_0;
            break;
        case E_MHAL_AO_IF_ECHO_A_0:
        case E_MHAL_AO_IF_ECHO_A_1:
            nStart = E_AO_CH_ECHO_A_0;
            nEnd   = E_AO_CH_ECHO_A_1;
            break;
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            nStart = E_AO_CH_I2S_TX_A_0;
            nEnd   = E_AO_CH_I2S_TX_A_1;
            break;
        default:
            nStart = 0;
            nEnd   = 0;
            break;
    }

    if (bEn)
    {
        for (i = nStart; i <= nEnd; i++)
        {
            if (g_pAoIfStatusList[i].ncAttachedCount != 0)
            {
                goto out;
            }
        }
        bIsDoSetting = FALSE;
    }
    else
    {
        for (i = nStart; i <= nEnd; i++)
        {
            if (g_pAoIfStatusList[i].ncAttachedCount != 0)
            {
                goto out;
            }
        }
        bIsDoSetting = TRUE;
    }

out:
    *pbIsDoSetting = bIsDoSetting;
    return 0;
}

static MI_S32 _MhalAudioAiIfEnableByStatus(MHAL_AI_Dma_e enAiDma, MHAL_AI_IF_e eAiIf, MI_BOOL bEn)
{
    MI_S32  ret;
    MI_U8   nAtop;
    MI_BOOL bIsDoSetting = FALSE;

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
                nAtop = (MI_U8)HalAudGetAdcOutSel(E_AI_DEV_ADC_A) / 2;
                if (nAtop > 1)
                {
                    return -1;
                }

                ret = DrvAudEnableAtop((CHIP_AIO_ATOP_e)nAtop, bEn);
                if (ret != 0)
                {
                    return -1;
                }

                nAtop = (MI_U8)HalAudGetAdcOutSel(E_AI_DEV_ADC_B) / 2;
                if (nAtop > 1)
                {
                    return -1;
                }

                ret = DrvAudEnableAtop((CHIP_AIO_ATOP_e)nAtop, bEn);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        case E_MHAL_AI_IF_DMIC_A_0_1:
            ret = _MhalAudioAiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                return -1;
            }

            if (bIsDoSetting == TRUE)
            {
                ret = HalAudDigMicEnable(E_CHIP_AI_DMIC_A, bEn, 0);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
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

static MI_S32 _MhalAudioAoIfEnableByStatus(MHAL_AO_Dma_e enAoDma, MHAL_AO_IF_e eAoIf, MI_BOOL bEn)
{
    MI_S32  ret;
    MI_BOOL bIsDoSetting = FALSE;

    if (eAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(E_MHAL_AO_IF_DAC_A_0, bEn, &bIsDoSetting);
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

    if (eAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(E_MHAL_AO_IF_DAC_B_0, bEn, &bIsDoSetting);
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

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(E_MHAL_AO_IF_I2S_TX_A_0, bEn, &bIsDoSetting);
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

    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        ret = _MhalAudioAoCheckIfDoSettingByStatus(E_MHAL_AO_IF_I2S_TX_A_1, bEn, &bIsDoSetting);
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

static MI_S32 _MhalAudioAiEchoCfgByDma(MHAL_AI_Dma_e enAiDma)
{
    MI_S32     ret;
    int        i;
    SrcParam_t tSrcParam;
    AI_CH_e    eAiCh1, eAiCh2;

    if (enAiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    tSrcParam.nSampleRate = DrvAudGetDmaSampleRate((CHIP_AIO_DMA_e)enAiDma);

    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        if (g_pAiDmaStatusList[enAiDma].eAiIf[i] == E_MHAL_AI_IF_ECHO_A_0_1)
        {
            ret = _MhalAudioAiIfToDevCh(g_pAiDmaStatusList[enAiDma].eAiIf[i], &eAiCh1, &eAiCh2);
            if (ret != 0)
            {
                return -1;
            }

            ret = HalAudConfigSrcParam(eAiCh1, &tSrcParam);
            ret |= HalAudConfigSrcParam(eAiCh2, &tSrcParam);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

static MI_S32 _MhalAudioAiDmicSampleRateCfgByDma(MHAL_AI_Dma_e enAiDma, MI_BOOL *pbIsDigMicNeedUpdate)
{
    MI_S32 ret;

    if (*pbIsDigMicNeedUpdate == TRUE)
    {
        ret = HalAudConfigDigMicSampleRate(E_CHIP_AI_DMIC_A, g_pAiDmaStatusList[enAiDma].nSampleRate);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 _MhalAudioAiDmicChNumCfg(MI_BOOL *pbIsDigMicNeedUpdate)
{
    MI_S32 ret;
    MI_U8  nChNum = 0;

    if (*pbIsDigMicNeedUpdate == TRUE)
    {
        if (g_pAiDigMicStatusList[0].anDmicChAttachedCount[0] != 0)
        {
            nChNum = 1;
        }
        if (g_pAiDigMicStatusList[0].anDmicChAttachedCount[1] != 0)
        {
            nChNum = 2;
        }

        if (nChNum != 0)
        {
            ret = HalAudConfigDigMicChNum(E_CHIP_AI_DMIC_A, nChNum);
            if (ret != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

static MI_S32 _MhalAudioAiDmicStatusUpdate(MHAL_AI_IF_e eAiIf, MI_BOOL bEn, MI_BOOL *pbIsDigMicNeedUpdate)
{
    if (eAiIf == E_MHAL_AI_IF_DMIC_A_0_1)
    {
        if (bEn)
        {
            if (g_pAiDigMicStatusList[0].anDmicChAttachedCount[0] < DMIC_ATTACH_MAX)
            {
                g_pAiDigMicStatusList[0].anDmicChAttachedCount[0]++;
            }
            if (g_pAiDigMicStatusList[0].anDmicChAttachedCount[1] < DMIC_ATTACH_MAX)
            {
                g_pAiDigMicStatusList[0].anDmicChAttachedCount[1]++;
            }
        }
        else
        {
            if (g_pAiDigMicStatusList[0].anDmicChAttachedCount[0] == 0)
            {
                return -1;
            }
            g_pAiDigMicStatusList[0].anDmicChAttachedCount[0]--;

            if (g_pAiDigMicStatusList[0].anDmicChAttachedCount[1] == 0)
            {
                return -1;
            }
            g_pAiDigMicStatusList[0].anDmicChAttachedCount[1]--;
        }
        *pbIsDigMicNeedUpdate = TRUE;
    }

    return 0;
}

static MI_S32 _MhalAudioAiIfStatusUpdateAndAction(MHAL_AI_IF_e eAiIf, MI_BOOL bIsAttach)
{
    MI_S32  ret;
    AI_CH_e eAiCh1, eAiCh2;

    if (eAiIf == E_MHAL_AI_IF_NONE)
    {
        return 0;
    }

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

static MI_S32 _MhalAudioAoIfStatusUpdateAndAction(MHAL_AO_IF_e eAoIf, MI_BOOL bIsAttach)
{
    MI_S32  ret;
    int     i;
    MI_U8   nChNum = 0;
    AO_CH_e eAoCh[AO_CH_MAX];

    if (eAoIf == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }

    ret = _MhalAudioAoIfToDevCh(eAoIf, eAoCh, &nChNum);
    if (ret != 0)
    {
        return -1;
    }

    if (bIsAttach == TRUE)
    {
        for (i = 0; i < nChNum; i++)
        {
            g_pAoIfStatusList[eAoCh[i]].ncAttachedCount++;
            if (g_pAoIfStatusList[eAoCh[i]].ncAttachedCount == 2)
            {
                ret = HalAudAoIfMultiAttachAction(eAoCh[i], g_pAoIfStatusList[eAoCh[i]].ncAttachedCount);
                if (ret != 0)
                {
                    return -1;
                }
            }
            else if (g_pAoIfStatusList[eAoCh[i]].ncAttachedCount > 2)
            {
                return -1;
            }
        }
    }
    else
    {
        for (i = 0; i < nChNum; i++)
        {
            g_pAoIfStatusList[eAoCh[i]].ncAttachedCount--;
            if (g_pAoIfStatusList[eAoCh[i]].ncAttachedCount < 2)
            {
                ret = HalAudAoIfMultiAttachAction(eAoCh[i], g_pAoIfStatusList[eAoCh[i]].ncAttachedCount);
                if (ret != 0)
                {
                    return -1;
                }
            }
            else if (g_pAoIfStatusList[eAoCh[i]].ncAttachedCount != 2)
            {
                return -1;
            }
        }
    }

    return 0;
}

static MI_S32 _MhalAudioAiDetachDma(MHAL_AI_Dma_e enAiDma)
{
    MI_S32       ret;
    int          i;
    MHAL_AI_IF_e eAiIf;
    MI_BOOL      bIsDigMicNeedUpdate = FALSE;

    if (enAiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        eAiIf = g_pAiDmaStatusList[enAiDma].eAiIf[i];
        if (eAiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }

        if (enAiDma >= E_MHAL_AI_DMA_DIRECT_A)
        {
            ret = _MhalAudioAiDirectDettachCore(enAiDma, i, eAiIf);
        }
        else
        {
            ret = _MhalAudioAiDettachCore(enAiDma, i, eAiIf);
        }
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiDmicStatusUpdate(eAiIf, FALSE, &bIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfStatusUpdateAndAction(eAiIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfEnableByStatus(enAiDma, eAiIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        g_pAiDmaStatusList[enAiDma].eAiIf[i] = E_MHAL_AI_IF_NONE;
    }

    g_pAiDmaStatusList[enAiDma].nAttachedChNum = 0;
    g_pAiDmaStatusList[enAiDma].bIsAttached    = FALSE;

    if (enAiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = _MhalAudioAiDmicChNumCfg(&bIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 _MhalAudioAoDetachDma(MHAL_AO_Dma_e enAoDma)
{
    MI_S32       ret;
    int          i;
    MHAL_AO_IF_e eAoIf;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        eAoIf = g_pAoDmaStatusList[enAoDma].eAoIf[i];
        if (eAoIf == E_MHAL_AO_IF_NONE)
        {
            continue;
        }

        if (enAoDma >= E_MHAL_AO_DMA_DIRECT_A)
        {
            ret = _MhalAudioAoDirectDettachCore(enAoDma, i, eAoIf);
        }
        else
        {
            ret = _MhalAudioAoDettachCore(enAoDma, i, eAoIf);
        }
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAoIfStatusUpdateAndAction(eAoIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAoIfEnableByStatus(enAoDma, eAoIf, FALSE);
        if (ret != 0)
        {
            return -1;
        }

        g_pAoDmaStatusList[enAoDma].eAoIf[i] = E_MHAL_AO_IF_NONE;
    }

    g_pAoDmaStatusList[enAoDma].nAttachedChNum = 0;
    g_pAoDmaStatusList[enAoDma].bIsAttached    = FALSE;

    return 0;
}

static MI_S32 MhalAudioInit(void *pdata)
{
    MI_S32 ret;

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

static MI_S32 MhalAudioDeInit(void)
{
    MI_S32 ret;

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

static MI_S32 MhalAiIfSetting(MHAL_AI_IF_e enAiIf, void *pAiSetting)
{
    MI_S32 ret;

    switch (enAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_ECHO_A_0_1:
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
            ret = _MhalAudioConfigI2s(E_AI_DEV_I2S_RX_A, (MHAL_AUDIO_I2sCfg_t *)pAiSetting, TRUE);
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

static MI_S32 MhalAoIfSetting(MHAL_AO_IF_e enAoIf, void *pAoSetting)
{
    MI_S32 ret;

    switch (enAoIf)
    {
        case E_MHAL_AO_IF_DAC_A_0:
        case E_MHAL_AO_IF_DAC_B_0:
        case E_MHAL_AO_IF_ECHO_A_0:
        case E_MHAL_AO_IF_ECHO_A_1:
            break;
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            ret = _MhalAudioConfigI2s(AO_DEV_I2S_TX_A, (MHAL_AUDIO_I2sCfg_t *)pAoSetting, FALSE);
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

static MI_S32 MhalAiIfGain(MHAL_AI_IF_e enAiIf, MI_S16 s16LeftIfGain, MI_S16 s16RightIfGain)
{
    MI_S32  ret;
    AI_CH_e eAiCh1 = 0, eAiCh2 = 0;

    ret = _MhalAudioAiIfToDevCh(enAiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAiSetGain(eAiCh1, s16LeftIfGain);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAiSetGain(eAiCh2, s16RightIfGain);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoIfGain(MHAL_AO_IF_e enAoIf, MI_S16 s16IfGain)
{
    MI_S32  ret;
    int     i;
    MI_U8   nChNum = 0;
    AO_CH_e eAoCh[AO_CH_MAX];

    ret = _MhalAudioAoIfToDevCh(enAoIf, eAoCh, &nChNum);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nChNum; i++)
    {
        ret = HalAudAoSetGain(eAoCh[i], s16IfGain);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAiIfMute(MHAL_AI_IF_e enAiIf, MI_BOOL bLeftEnable, MI_BOOL bRightEnable)
{
    MI_S32  ret;
    AI_CH_e eAiCh1 = 0, eAiCh2 = 0;

    ret = _MhalAudioAiIfToDevCh(enAiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAiSetIfMute(eAiCh1, bLeftEnable);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAiSetIfMute(eAiCh2, bRightEnable);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoIfMute(MHAL_AO_IF_e enAoIf, MI_BOOL bEnable)
{
    MI_S32  ret;
    int     i;
    MI_U8   nChNum = 0;
    AO_CH_e eAoCh[AO_CH_MAX];

    ret = _MhalAudioAoIfToDevCh(enAoIf, eAoCh, &nChNum);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nChNum; i++)
    {
        ret = HalAudAoSetIfMute(eAoCh[i], bEnable);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAiDpgaGain(MHAL_AI_Dma_e enAiDma, MI_U8 u8ChId, MI_S16 s16Gain)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    AI_CH_e        eAiCh1 = 0, eAiCh2 = 0;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(enAiDma);

    if (u8ChId >= E_MHAL_AI_DMA_CH_SLOT_TOTAL * 2)
    {
        return -1;
    }

    ret = _MhalAudioAiIfToDevCh(g_pAiDmaStatusList[enAiDma].eAiIf[u8ChId / 2], &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAiSetDpgaGain(eAioDma, u8ChId, (u8ChId & 1) ? eAiCh2 : eAiCh1, s16Gain);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiDpgaMute(MHAL_AI_Dma_e enAiDma, MI_U8 u8ChId, MI_BOOL bEnable)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    AI_CH_e        eAiCh1 = 0, eAiCh2 = 0;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    eAioDma = AI_DMA_TO_CHIP(enAiDma);

    if (u8ChId >= E_MHAL_AI_DMA_CH_SLOT_TOTAL * 2)
    {
        return -1;
    }

    ret = _MhalAudioAiIfToDevCh(g_pAiDmaStatusList[enAiDma].eAiIf[u8ChId / 2], &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAiSetDpgaMute(eAioDma, u8ChId, (u8ChId & 1) ? eAiCh2 : eAiCh1, bEnable);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoDpgaGain(MHAL_AO_Dma_e enAoDma, MI_U8 u8ChId, MI_S16 s16Gain, MHAL_AUDIO_GainFading_e enFading)
{
    MI_S32  ret;
    int     i;
    CHIP_AIO_DMA_e eAioDma;
    MI_U8   nChNum = 0;
    AO_CH_e eAoCh[AO_CH_MAX];

    if (!AO_DMA_IS_ATTACHED(enAoDma))
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(enAoDma);

    if (u8ChId >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        return -1;
    }

    ret = _MhalAudioAoIfToDevCh(g_pAoDmaStatusList[enAoDma].eAoIf[u8ChId], eAoCh, &nChNum);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nChNum; i++)
    {
        ret = HalAudAoSetDpgaGain(eAioDma, u8ChId, eAoCh[i], s16Gain, enFading);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAoDpgaMute(MHAL_AO_Dma_e enAoDma, MI_U8 u8ChId, MI_BOOL bEnable, MHAL_AUDIO_GainFading_e enFading)
{
    MI_S32  ret;
    int     i;
    CHIP_AIO_DMA_e eAioDma;
    MI_U8   nChNum = 0;
    AO_CH_e eAoCh[AO_CH_MAX];

    if (!AO_DMA_IS_ATTACHED(enAoDma))
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(enAoDma);

    if (u8ChId >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        return -1;
    }

    ret = _MhalAudioAoIfToDevCh(g_pAoDmaStatusList[enAoDma].eAoIf[u8ChId], eAoCh, &nChNum);
    if (ret != 0)
    {
        return -1;
    }

    for (i = 0; i < nChNum; i++)
    {
        ret = HalAudAoSetDpgaMute(eAioDma, u8ChId, eAoCh[i], bEnable, enFading);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAiConfig(MHAL_AI_Dma_e enAiDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    MI_S32     ret;
    MI_U16     nBitWidth;
    DmaParam_t tDmaParam;

    if (enAiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    g_pAiDmaStatusList[enAiDma].nSampleRate = pstDmaConfig->enRate;

    if (enAiDma >= E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = DrvAudConfigSrcInputClock(pstDmaConfig->enRate);
        if (ret != 0)
        {
            return -1;
        }

        return 0;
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

    tDmaParam.pDmaBuf       = pstDmaConfig->pu8DmaArea;
    tDmaParam.nPhysDmaAddr  = pstDmaConfig->phyDmaAddr;
    tDmaParam.nBufferSize   = pstDmaConfig->u32BufferSize;
    tDmaParam.nChannels     = pstDmaConfig->u16Channels;
    tDmaParam.nBitWidth     = nBitWidth;
    tDmaParam.nSampleRate   = pstDmaConfig->enRate;
    tDmaParam.nPeriodSize   = pstDmaConfig->u32PeriodSize;
    tDmaParam.nInterleaved  = pstDmaConfig->bInterleaved;
    tDmaParam.bIsOnlyEvenCh = pstDmaConfig->u8IsOnlyEvenCh;
    tDmaParam.private       = NULL;

    if (tDmaParam.nChannels != 1 && tDmaParam.nChannels != 2 && tDmaParam.nChannels != 4
        && tDmaParam.nChannels != 8 && tDmaParam.nChannels != 16)
    {
        return -1;
    }

    if (tDmaParam.bIsOnlyEvenCh == TRUE)
    {
        ret = HalAudDmaMonoEnable((CHIP_AIO_DMA_e)enAiDma, TRUE, FALSE);
    }
    else
    {
        ret = HalAudDmaMonoEnable((CHIP_AIO_DMA_e)enAiDma, FALSE, FALSE);
    }
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudConfigDmaParam((CHIP_AIO_DMA_e)enAiDma, &tDmaParam);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoConfig(MHAL_AO_Dma_e enAoDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MI_U16         nBitWidth;
    DmaParam_t     tDmaParam;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    g_pAoDmaStatusList[enAoDma].nSampleRate = pstDmaConfig->enRate;

    if (enAoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        HalAudDirectDmaRateSet(pstDmaConfig->enRate);
        DrvAudDirectDmaIsOnlyEvenCh(AO_DMA_TO_CHIP(enAoDma), pstDmaConfig->u8IsOnlyEvenCh);
        return 0;
    }

    eAioDma = AO_DMA_TO_CHIP(enAoDma);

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

    tDmaParam.pDmaBuf       = pstDmaConfig->pu8DmaArea;
    tDmaParam.nPhysDmaAddr  = pstDmaConfig->phyDmaAddr;
    tDmaParam.nBufferSize   = pstDmaConfig->u32BufferSize;
    tDmaParam.nChannels     = pstDmaConfig->u16Channels;
    tDmaParam.nBitWidth     = nBitWidth;
    tDmaParam.nSampleRate   = pstDmaConfig->enRate;
    tDmaParam.nPeriodSize   = pstDmaConfig->u32PeriodSize;
    tDmaParam.nInterleaved  = pstDmaConfig->bInterleaved;
    tDmaParam.bIsOnlyEvenCh = pstDmaConfig->u8IsOnlyEvenCh;

    if (tDmaParam.bIsOnlyEvenCh == TRUE)
    {
        if (pstDmaConfig->enChMode == E_MHAL_AO_CH_MODE_DOUBLE_MONO)
        {
            ret = HalAudDmaMonoEnable(eAioDma, TRUE, TRUE);
        }
        else
        {
            ret = HalAudDmaMonoEnable(eAioDma, TRUE, FALSE);
        }
    }
    else
    {
        ret = HalAudDmaMonoEnable(eAioDma, FALSE, FALSE);
    }
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudAoSetChannelMode(eAioDma, tDmaParam.bIsOnlyEvenCh, (AudAoChMode_e)pstDmaConfig->enChMode);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudConfigDmaParam(eAioDma, &tDmaParam);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiOpen(MHAL_AI_Dma_e enAiDma)
{
    MI_S32 ret;

    if (enAiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    if (enAiDma >= E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = HalAudAiSetIfSampleRate(g_pAiDmaStatusList[enAiDma].eAiIf[0], (CHIP_AIO_DMA_e)enAiDma, g_pAiDmaStatusList[enAiDma].nSampleRate);
        if (ret != 0)
        {
            return -1;
        }
    }
    else
    {
        ret = DrvAudOpenDma((CHIP_AIO_DMA_e)enAiDma);
        if (ret != 0)
        {
            return -1;
        }

        ret = DrvAudPrepareDma((CHIP_AIO_DMA_e)enAiDma);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAoOpen(MHAL_AO_Dma_e enAoDma)
{
    MI_S32 ret;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    if (enAoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        ret = HalAudAoSetIfSampleRate(g_pAoDmaStatusList[enAoDma].eAoIf[0], g_pAoDmaStatusList[enAoDma].nSampleRate);
        if (ret != 0)
        {
            return -1;
        }
    }
    else
    {
        ret = DrvAudOpenDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
        if (ret != 0)
        {
            return -1;
        }

        ret = DrvAudPrepareDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAiAttach(MHAL_AI_Attach_t *pAiAttach)
{
    MI_S32        ret;
    MI_BOOL       bIsDigMicNeedUpdate = FALSE;
    int           i;
    MHAL_AI_Dma_e enAiDma;
    MHAL_AI_IF_e  eAiIf;
    AI_ATTACH_t   tAiAttach;

    enAiDma = pAiAttach->enAiDma;
    if (enAiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        eAiIf = pAiAttach->aenAiIf[i];
        if (eAiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }

        if (enAiDma >= E_MHAL_AI_DMA_DIRECT_A)
        {
            ret = _MhalAudioAiDirectAttachCore(enAiDma, i, eAiIf);
        }
        else
        {
            ret = _MhalAudioAiAttachCore(enAiDma, i, eAiIf);
        }
        if (ret != 0)
        {
            return -1;
        }

        ret = HalAudAiSetIfSampleRate(eAiIf, (CHIP_AIO_DMA_e)enAiDma, g_pAiDmaStatusList[enAiDma].nSampleRate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiDmicStatusUpdate(eAiIf, TRUE, &bIsDigMicNeedUpdate);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfStatusUpdateAndAction(eAiIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAiIfEnableByStatus(enAiDma, eAiIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        g_pAiDmaStatusList[enAiDma].bIsAttached    = TRUE;
        g_pAiDmaStatusList[enAiDma].nAttachedChNum = (i + 1) * 2;
        g_pAiDmaStatusList[enAiDma].eAiIf[i]       = eAiIf;
    }

    ret = _MhalAudioAiDmicSampleRateCfgByDma(enAiDma, &bIsDigMicNeedUpdate);
    if (ret != 0)
    {
        return -1;
    }

    ret = _MhalAudioAiDmicChNumCfg(&bIsDigMicNeedUpdate);
    if (ret != 0)
    {
        return -1;
    }

    if (enAiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = _MhalAudioAiEchoCfgByDma(enAiDma);
        if (ret != 0)
        {
            return -1;
        }

        tAiAttach.enAiDma = (CHIP_AIO_DMA_e)enAiDma;
        for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
        {
            tAiAttach.eAiIf[i] = g_pAiDmaStatusList[enAiDma].eAiIf[i];
        }

        ret = HalAudAiSetClkRefAndMch(&tAiAttach);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAoAttach(MHAL_AO_Attach_t *pAoAttach)
{
    MI_S32        ret;
    MHAL_AO_Dma_e enAoDma;
    MI_U8         nAoDmaCh;
    MHAL_AO_IF_e  eAoIf;
    AO_ATTACH_t   tAoAttach;

    enAoDma = pAoAttach->enAoDma;
    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    nAoDmaCh = pAoAttach->nAoDmaCh;
    eAoIf    = pAoAttach->enAoIf & ~g_pAoDmaStatusList[enAoDma].eAoIf[nAoDmaCh];

    if (eAoIf != E_MHAL_AO_IF_NONE)
    {
        if (enAoDma >= E_MHAL_AO_DMA_DIRECT_A)
        {
            ret = _MhalAudioAoDirectAttachCore(enAoDma, nAoDmaCh, eAoIf);
        }
        else
        {
            ret = _MhalAudioAoAttachCore(enAoDma, nAoDmaCh, eAoIf, pAoAttach->nUseSrc);
        }
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAoIfStatusUpdateAndAction(eAoIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        ret = _MhalAudioAoIfEnableByStatus(enAoDma, eAoIf, TRUE);
        if (ret != 0)
        {
            return -1;
        }

        if (g_pAoDmaStatusList[enAoDma].eAoIf[nAoDmaCh] == E_MHAL_AO_IF_NONE)
        {
            g_pAoDmaStatusList[enAoDma].nAttachedChNum++;
            g_pAoDmaStatusList[enAoDma].bIsAttached = TRUE;
        }
        g_pAoDmaStatusList[enAoDma].eAoIf[nAoDmaCh] |= eAoIf;
    }

    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        tAoAttach.enAoDma  = enAoDma;
        tAoAttach.eAoIf[0] = g_pAoDmaStatusList[enAoDma].eAoIf[0];
        tAoAttach.eAoIf[1] = g_pAoDmaStatusList[enAoDma].eAoIf[1];

        ret = HalAudAoSetClkRef(&tAoAttach);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 MhalAoDetach(MHAL_AO_Attach_t *pAoAttach)
{
    MI_S32        ret;
    MHAL_AO_Dma_e enAoDma;
    MI_U8         nAoDmaCh;
    MHAL_AO_IF_e  eAoIf;
    AO_ATTACH_t   tAoAttach;
    MI_BOOL       bIsDoSetting = FALSE;

    enAoDma = pAoAttach->enAoDma;
    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    nAoDmaCh = pAoAttach->nAoDmaCh;
    eAoIf    = pAoAttach->enAoIf & g_pAoDmaStatusList[enAoDma].eAoIf[nAoDmaCh];
    if (eAoIf == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }

    if (enAoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        ret = _MhalAudioAoDirectDettachCore(enAoDma, nAoDmaCh, eAoIf);
    }
    else
    {
        ret = _MhalAudioAoDettachCore(enAoDma, nAoDmaCh, eAoIf);
    }
    if (ret != 0)
    {
        return -1;
    }

    ret = _MhalAudioAoIfStatusUpdateAndAction(eAoIf, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    ret = _MhalAudioAoIfEnableByStatus(enAoDma, eAoIf, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    g_pAoDmaStatusList[enAoDma].eAoIf[nAoDmaCh] &= ~eAoIf;
    if (g_pAoDmaStatusList[enAoDma].eAoIf[nAoDmaCh] == E_MHAL_AO_IF_NONE)
    {
        if (g_pAoDmaStatusList[enAoDma].nAttachedChNum == 0)
        {
            return -1;
        }

        g_pAoDmaStatusList[enAoDma].nAttachedChNum--;
        if (g_pAoDmaStatusList[enAoDma].nAttachedChNum == 0)
        {
            g_pAoDmaStatusList[enAoDma].bIsAttached = FALSE;
        }
    }

    tAoAttach.enAoDma  = enAoDma;
    tAoAttach.eAoIf[0] = eAoIf;
    tAoAttach.eAoIf[1] = eAoIf;

    _MhalAudioAoCheckIfDoSettingByStatus(eAoIf, FALSE, &bIsDoSetting);
    if (bIsDoSetting)
    {
        HalAudAoSetClkUnRef(&tAoAttach);
    }

    return 0;
}

static MI_S32 MhalAiClose(MHAL_AI_Dma_e enAiDma)
{
    MI_S32 ret;

    if (enAiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = DrvAudCloseDma((CHIP_AIO_DMA_e)enAiDma);
        if (ret != 0)
        {
            return -1;
        }
    }

    ret = _MhalAudioAiDetachDma(enAiDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoClose(MHAL_AO_Dma_e enAoDma)
{
    MI_S32 ret;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        ret = DrvAudCloseDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
        if (ret != 0)
        {
            return -1;
        }
    }

    ret = _MhalAudioAoDetachDma(enAoDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiStart(MHAL_AI_Dma_e enAiDma)
{
    MI_S32 ret;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    ret = DrvAudStartDma(AI_DMA_TO_CHIP(enAiDma));
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoStart(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    eAioDma = AO_DMA_TO_CHIP(enAoDma);

    DrvAudDmaIntEnable(eAioDma, FALSE, FALSE);

    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_IsXrun(E_MHAL_AO_DMA_A);

    ret = DrvAudStartDma(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiStop(MHAL_AI_Dma_e enAiDma)
{
    MI_S32 ret;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    ret = DrvAudStopDma(AI_DMA_TO_CHIP(enAiDma));
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoStop(MHAL_AO_Dma_e enAoDma)
{
    MI_S32 ret;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    ret = DrvAudStopDma(AO_DMA_TO_CHIP(enAoDma));
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiReadData(MHAL_AI_Dma_e enAiDma, void *pRdBuffer, MI_U32 u32Size)
{
    MI_S32 s32ReadSize;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    s32ReadSize = DrvAudReadPcm((CHIP_AIO_DMA_e)enAiDma, pRdBuffer, u32Size);
    if (s32ReadSize < 0)
    {
        return -1;
    }

    return s32ReadSize;
}

static MI_S32 MhalAoWriteData(MHAL_AO_Dma_e enAoDma, void *pWrBuffer, MI_U32 u32Size)
{
    MI_S32 s32WriteSize;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    s32WriteSize = DrvAudWritePcm(enAoDma + E_CHIP_AIO_DMA_AO_START, pWrBuffer, u32Size);
    if (s32WriteSize < 0)
    {
        return -1;
    }

    return s32WriteSize;
}

static MI_BOOL MhalAiIsXrun(MHAL_AI_Dma_e enAiDma)
{
    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return FALSE;
    }

    if (!DrvAudIsXrun((CHIP_AIO_DMA_e)enAiDma))
    {
        return FALSE;
    }

    DrvAudPrepareDma((CHIP_AIO_DMA_e)enAiDma);

    return TRUE;
}

static MI_BOOL MhalAoIsXrun(MHAL_AO_Dma_e enAoDma)
{
    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return FALSE;
    }

    if (!DrvAudIsXrun(enAoDma + E_CHIP_AIO_DMA_AO_START))
    {
        return FALSE;
    }

    DrvAudPrepareDma(enAoDma + E_CHIP_AIO_DMA_AO_START);

    return TRUE;
}

static MI_S32 MhalAiPrepareToRestart(MHAL_AI_Dma_e enAiDma)
{
    MI_S32 ret;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    ret = DrvAudStopDma((CHIP_AIO_DMA_e)enAiDma);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudPrepareDma((CHIP_AIO_DMA_e)enAiDma);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoPrepareToRestart(MHAL_AO_Dma_e enAoDma)
{
    MI_S32 ret;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    ret = DrvAudStopDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudPrepareDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiGetCurrDataLen(MHAL_AI_Dma_e enAiDma, MI_U32 *len)
{
    MI_S32 ret;

    if (!AI_DMA_IS_ATTACHED(enAiDma))
    {
        return -1;
    }

    ret = DrvAudGetBufCurrDataLen((CHIP_AIO_DMA_e)enAiDma, len);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoGetCurrDataLen(MHAL_AO_Dma_e enAoDma, MI_U32 *len)
{
    MI_S32 ret;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    ret = DrvAudGetBufCurrDataLen(enAoDma + E_CHIP_AIO_DMA_AO_START, len);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_BOOL MhalAiIsDmaFree(MHAL_AI_Dma_e enAiDma)
{
    if (AI_DMA_IS_ATTACHED(enAiDma))
    {
        return TRUE;
    }

    return FALSE;
}

static MI_BOOL MhalAoIsDmaFree(MHAL_AO_Dma_e enAoDma)
{
    if (AO_DMA_IS_ATTACHED(enAoDma))
    {
        return TRUE;
    }

    return FALSE;
}

static MI_S32 MhalAoPause(MHAL_AO_Dma_e enAoDma)
{
    MI_S32 ret;

    if (!AO_DMA_IS_ATTACHED(enAoDma))
    {
        return -1;
    }

    ret = DrvAudPauseDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoResume(MHAL_AO_Dma_e enAoDma)
{
    MI_S32 ret;

    if (!AO_DMA_IS_ATTACHED(enAoDma))
    {
        return -1;
    }

    ret = DrvAudResumeDma(enAoDma + E_CHIP_AIO_DMA_AO_START);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAudioSineGenStart(MHAL_SineGen_e enSineGen, MHAL_SineGen_Cfg_t *pstSineGenConfig)
{
    MI_S32 ret;

    ret = HalAudDmaSineGenSetting(enSineGen, pstSineGenConfig->enFreq, pstSineGenConfig->s8Gain);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudDmaSineGenEnable(enSineGen, TRUE);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAudioSineGenStop(MHAL_SineGen_e enSineGen)
{
    MI_S32 ret;

    ret = HalAudDmaSineGenEnable(enSineGen, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoMixerSetting(MHAL_AO_Mixer_e enAoMixer, MHAL_AUDIO_MixerCfg_t *pstMixerConfig)
{
    MI_S32      ret;
    AudMchSel_e eSrc;

    switch (enAoMixer)
    {
        case E_MHAL_AO_MIXER_A:
            eSrc = E_AUD_MCH_SEL_SRC01;
            break;
        case E_MHAL_AO_MIXER_B:
            eSrc = E_AUD_MCH_SEL_SRC23;
            break;
        default:
            return -1;
    }

    ret = HalAudSetSrcOutSampleRate(eSrc, pstMixerConfig->enMixerRate);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAoSetChannelMode(MHAL_AO_Dma_e enAoDma, MHAL_AO_ChMode_e enChMode)
{
    MI_S32 ret;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    ret = DrvAudAoSetChannelModeDynamic(enAoDma + E_CHIP_AIO_DMA_AO_START, (AudAoChMode_e)enChMode);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 MhalAiI2sRxChSwap(MHAL_AI_IF_e enAiIf, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    switch (enAiIf)
    {
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
        case E_MHAL_AI_IF_I2S_RX_A_8_9:
        case E_MHAL_AI_IF_I2S_RX_A_10_11:
        case E_MHAL_AI_IF_I2S_RX_A_12_13:
        case E_MHAL_AI_IF_I2S_RX_A_14_15:
            HalAudI2sDynamicChSwap(E_CHIP_AIO_I2S_RX_A, nSwap_0_2, nSwap_0_4, nSwap_L_R, nSwap_0_8);
            break;
        default:
            break;
    }

    return 0;
}

static MI_S32 MhalAoI2sTxChSwap(MHAL_AO_IF_e enAoIf, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    switch (enAoIf)
    {
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            HalAudI2sDynamicChSwap(E_CHIP_AIO_I2S_TX_A, nSwap_0_2, nSwap_0_4, nSwap_L_R, nSwap_0_8);
            break;
        default:
            break;
    }

    return 0;
}

static MI_S32 MhalAiSetIntCallBackConfig(MHAL_AI_Dma_e enAiDma, MHAL_AUDIO_IntCallBackConfig_t *pstIntCbCfg)
{
    CHIP_AIO_DMA_e eAioDma;

    if (enAiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }

    eAioDma = (CHIP_AIO_DMA_e)(enAiDma);

    if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE)
    {
        HalAudDmaThdIntEnable(eAioDma, TRUE);
        g_aRuntimeData[eAioDma].DmaThdCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaThdPar = pstIntCbCfg->pParam;
    }
    else if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_AI_XRUN)
    {
        g_aRuntimeData[eAioDma].DmaXrunCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaXrunPar = pstIntCbCfg->pParam;
    }

    return 0;
}

static MI_S32 MhalAoSetIntCallBackConfig(MHAL_AO_Dma_e enAoDma, MHAL_AUDIO_IntCallBackConfig_t *pstIntCbCfg)
{
    CHIP_AIO_DMA_e eAioDma;

    if (enAoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }

    eAioDma = (CHIP_AIO_DMA_e)(enAoDma + E_CHIP_AIO_DMA_AO_START);

    if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE)
    {
        HalAudDmaThdIntEnable(eAioDma, TRUE);
        g_aRuntimeData[eAioDma].DmaThdCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaThdPar = pstIntCbCfg->pParam;
    }
    else if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_AO_XRUN)
    {
        g_aRuntimeData[eAioDma].DmaXrunCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaXrunPar = pstIntCbCfg->pParam;
    }

    return 0;
}

static MI_S32 MhalAiDmicBckExtMode(MI_BOOL Enable)
{
    HalDtsDmicBckExtMode(Enable);

    return 0;
}

static void MhalAudioResume(void)
{
    if (MHAL_IsSuspend == 1)
    {
        DrvAudInit();
        MHAL_IsSuspend--;
    }
}

static void MhalAudioSuspend(void)
{
    int i;

    if (MHAL_IsSuspend == 0)
    {
        for (i = 0; i < E_CHIP_AIO_DMA_AI_END; i++)
        {
            if (g_aRuntimeData[i].nStatus >= PCM_STATUS_OPEN)
            {
                if (g_aRuntimeData[i].nStatus == PCM_STATUS_RUNNING)
                {
                    MhalAiStop(i);
                }
                MhalAiClose(i);
            }
        }

        for (i = E_CHIP_AIO_DMA_AO_START; i < E_CHIP_AIO_DMA_AO_END; i++)
        {
            if (g_aRuntimeData[i].nStatus >= PCM_STATUS_OPEN)
            {
                if (g_aRuntimeData[i].nStatus == PCM_STATUS_RUNNING)
                {
                    MhalAoStop(i - E_CHIP_AIO_DMA_AO_START);
                }
                MhalAoClose(i - E_CHIP_AIO_DMA_AO_START);
            }
        }

        DrvAudDeInit();
        MHAL_IsSuspend++;
    }
}

void MHAL_AUDIO_Module_Init(void)
{
    if (g_nModuleInitialed == 0)
    {
        CamOsMutexInit(&g_tAudInitMutex);
    }
    g_nModuleInitialed++;
}

void MHAL_AUDIO_Module_DeInit(void)
{
    if (g_nModuleInitialed == 1)
    {
        CamOsMutexDestroy(&g_tAudInitMutex);
    }
    g_nModuleInitialed--;
}

MHAL_AUDIO_InternalApi_t g_stMhalAudioInternalApi = {
    .pMHAL_AUDIO_Init                    = MhalAudioInit,
    .pMHAL_AUDIO_DeInit                  = MhalAudioDeInit,
    .pMHAL_AUDIO_AI_If_Setting           = MhalAiIfSetting,
    .pMHAL_AUDIO_AO_If_Setting           = MhalAoIfSetting,
    .pMHAL_AUDIO_AI_If_Gain              = MhalAiIfGain,
    .pMHAL_AUDIO_AO_If_Gain              = MhalAoIfGain,
    .pMHAL_AUDIO_AI_If_Mute              = MhalAiIfMute,
    .pMHAL_AUDIO_AO_If_Mute              = MhalAoIfMute,
    .pMHAL_AUDIO_AI_Dpga_Gain            = MhalAiDpgaGain,
    .pMHAL_AUDIO_AO_Dpga_Gain            = MhalAoDpgaGain,
    .pMHAL_AUDIO_AI_Dpga_Mute            = MhalAiDpgaMute,
    .pMHAL_AUDIO_AO_Dpga_Mute            = MhalAoDpgaMute,
    .pMHAL_AUDIO_AI_Config               = MhalAiConfig,
    .pMHAL_AUDIO_AO_Config               = MhalAoConfig,
    .pMHAL_AUDIO_AI_Open                 = MhalAiOpen,
    .pMHAL_AUDIO_AO_Open                 = MhalAoOpen,
    .pMHAL_AUDIO_AI_Attach               = MhalAiAttach,
    .pMHAL_AUDIO_AO_Attach               = MhalAoAttach,
    .pMHAL_AUDIO_AO_Detach               = MhalAoDetach,
    .pMHAL_AUDIO_AI_Close                = MhalAiClose,
    .pMHAL_AUDIO_AO_Close                = MhalAoClose,
    .pMHAL_AUDIO_AI_Start                = MhalAiStart,
    .pMHAL_AUDIO_AO_Start                = MhalAoStart,
    .pMHAL_AUDIO_AI_Stop                 = MhalAiStop,
    .pMHAL_AUDIO_AO_Stop                 = MhalAoStop,
    .pMHAL_AUDIO_AI_Read_Data            = MhalAiReadData,
    .pMHAL_AUDIO_AO_Write_Data           = MhalAoWriteData,
    .pMHAL_AUDIO_AI_IsXrun               = MhalAiIsXrun,
    .pMHAL_AUDIO_AO_IsXrun               = MhalAoIsXrun,
    .pMHAL_AUDIO_AI_PrepareToRestart     = MhalAiPrepareToRestart,
    .pMHAL_AUDIO_AO_PrepareToRestart     = MhalAoPrepareToRestart,
    .pMHAL_AUDIO_AI_GetCurrDataLen       = MhalAiGetCurrDataLen,
    .pMHAL_AUDIO_AO_GetCurrDataLen       = MhalAoGetCurrDataLen,
    .pMHAL_AUDIO_AI_IsDmaFree            = MhalAiIsDmaFree,
    .pMHAL_AUDIO_AO_IsDmaFree            = MhalAoIsDmaFree,
    .pMHAL_AUDIO_AO_Pause                = MhalAoPause,
    .pMHAL_AUDIO_AO_Resume               = MhalAoResume,
    .pMHAL_AUDIO_SineGen_Start           = MhalAudioSineGenStart,
    .pMHAL_AUDIO_SineGen_Stop            = MhalAudioSineGenStop,
    .pMHAL_AUDIO_AO_SetChannelMode       = MhalAoSetChannelMode,
    .pMHAL_AUDIO_AO_Mixer_Setting        = MhalAoMixerSetting,
    .pMHAL_AUDIO_I2sRxChSwap             = MhalAiI2sRxChSwap,
    .pMHAL_AUDIO_I2sTxChSwap             = MhalAoI2sTxChSwap,
    .pMHAL_AUDIO_AI_SetIntCallBackConfig = MhalAiSetIntCallBackConfig,
    .pMHAL_AUDIO_AO_SetIntCallBackConfig = MhalAoSetIntCallBackConfig,
    .pMHAL_AUDIO_DmicBckExtMode          = MhalAiDmicBckExtMode,
    .pMHAL_AUDIO_Resume                  = MhalAudioResume,
    .pMHAL_AUDIO_Suspend                 = MhalAudioSuspend,
};

MHAL_AUDIO_InternalApi_t *MHAL_AUDIO_GetInternalApi(void)
{
    return &g_stMhalAudioInternalApi;
}

