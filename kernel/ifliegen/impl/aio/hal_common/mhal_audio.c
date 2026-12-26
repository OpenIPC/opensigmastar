#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"
#include "mhal_audio_datatype.h"
#include "hal_audio_api.h"
#include "mhal_audio.h"
#include "drv_audio.h"
#include "drv_audio_api.h"
#include "drv_audio_pri.h"

#define AO_DEV_I2S_TX_A          6
#define DMIC_CH_NUM              8
#define DMIC_ATTACH_MAX          (E_MHAL_AI_DMA_TOTAL * E_MHAL_AI_DMA_CH_SLOT_TOTAL)
#define AO_CH_MAX                16
#define IS_VALID_CH_NUM(_num)    ((_num) == 1 || (_num) == 2 || (_num) == 4 || (_num) == 8 || (_num) == 16)
#define AI_DMA_TO_CHIP(_dma)     ((CHIP_AIO_DMA_e)((_dma) + E_CHIP_AIO_DMA_AI_START))
#define AO_DMA_TO_CHIP(_dma)     ((CHIP_AIO_DMA_e)((_dma) + E_CHIP_AIO_DMA_AO_START))
#define AI_DIRECT_TO_AO_DMA(_dma) ((_dma) == E_MHAL_AI_DMA_DIRECT_B ? E_MHAL_AO_DMA_DIRECT_B : E_MHAL_AO_DMA_DIRECT_A)
#define AO_DIRECT_TO_AI_DMA(_dma) ((_dma) == E_MHAL_AO_DMA_DIRECT_B ? E_MHAL_AI_DMA_DIRECT_B : E_MHAL_AI_DMA_DIRECT_A)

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
    MI_U32 anDmicChAttachedCount[DMIC_CH_NUM];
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

extern PcmRuntimeData_t         g_aRuntimeData[E_CHIP_AIO_DMA_TOTAL];
extern MHAL_AUDIO_InternalApi_t g_stMhalAudioInternalApi;

static CamOsMutex_t    gp_tAudInitMutex;
static volatile MI_S16 g_nInitialed;
static volatile MI_S16 g_nModuleInitialed;

static MHAL_AI_Dma_Status_t    g_pAiDmaStatusList[E_MHAL_AI_DMA_TOTAL];
static MHAL_AO_Dma_Status_t    g_pAoDmaStatusList[E_MHAL_AO_DMA_TOTAL];
static MHAL_AI_DigMic_Status_t g_pAiDigMicStatusList[E_CHIP_AI_DMIC_TOTAL];
static MHAL_AO_If_Ch_Status_t  g_pAoIfStatusList[E_AO_CH_TOTAL];
static MHAL_AI_If_Ch_Status_t  g_pAiIfStatusList[E_AI_CH_TOTAL];
static MI_U8                   g_mhalIsSuspend;

static MI_S32 _MHAL_AUDIO_DirectAttachCore(MHAL_Direct_Attach_t *pDirectAttach);
static MI_S32 _MHAL_AUDIO_DirectDettachCore(MHAL_Direct_Attach_t *pDirectAttach);
static MI_S32 _MHAL_AUDIO_AiIfToDevCh(MHAL_AI_IF_e eAiIf, AI_CH_e *peAiCh1, AI_CH_e *peAiCh2);
static MI_S32 _MHAL_AUDIO_AoIfToDevCh(MHAL_AO_IF_e eAoIf, AO_CH_e *peAoCh, MI_U8 *pnGetNum);
static MI_S32 _MHAL_AUDIO_AiCheckIfDoSettingByStatus(MHAL_AI_IF_e eAiIf, MI_BOOL bEn, MI_BOOL *pbIsDoSetting);
static MI_S32 _MHAL_AUDIO_AoCheckIfDoSettingByStatus(MHAL_AO_IF_e eAoIf, MI_BOOL bEn, MI_BOOL *pbIsDoSetting);

static MI_S32 _MHAL_AUDIO_AiAttachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    MI_S32         ret = 0;
    MI_U8          nDmaCh1, nDmaCh2;
    CHIP_AIO_DMA_e eAioDma;
    MI_S32         line = 0;

    eAioDma = AI_DMA_TO_CHIP(enAiDma);
    nDmaCh1 = nAiDmaChSlotNum * 2;
    nDmaCh2 = nAiDmaChSlotNum * 2 + 1;
    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh1, E_AI_CH_ADC_A_0);
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh2, E_AI_CH_ADC_B_0);
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh1, E_AI_CH_DMIC_A_0);
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh2, E_AI_CH_DMIC_A_1);
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh1, E_AI_CH_ECHO_A_0);
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh2, E_AI_CH_ECHO_A_1);
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh1, E_AI_CH_I2S_RX_A_0);
            ret |= HAL_AUDIO_SetAiPath(eAioDma, nDmaCh2, E_AI_CH_I2S_RX_A_1);
            break;
        default:
            line = 359;
            goto FAIL;
    }
    if (ret != 0)
    {
        line = 367;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(374, "%s[%d] enAiDma[%d] nAiDmaChSlotNum[%d] eAiIf[%d]error\n", __FUNCTION__, line, enAiDma, nAiDmaChSlotNum, eAiIf);
    return -1;
}

static AO_CH_e _MHAL_AUDIO_AoIfToAoCh(MHAL_AO_IF_e eAoIf)
{
    MI_U32 u32VaildBit = 0;

    if (eAoIf <= E_MHAL_AO_IF_NONE || eAoIf >= E_MHAL_AO_IF_MAX)
    {
        return E_AO_CH_NONE;
    }
    while (!(eAoIf & (1 << u32VaildBit)))
    {
        u32VaildBit++;
    }
    u32VaildBit++;
    if (u32VaildBit >= E_AO_CH_TOTAL)
    {
        return E_AO_CH_NONE;
    }
    return u32VaildBit;
}

static MI_S32 _MHAL_AUDIO_AoAttachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf, MI_BOOL nUseSrc)
{
    MI_S32         ret = 0;
    MI_U8          nDmaCh, u8chNumb;
    CHIP_AIO_DMA_e eAioDma;
    MI_S32         line = 0;
    AO_CH_e        eAoCh;

    eAioDma = AO_DMA_TO_CHIP(enAoDma);
    nDmaCh  = nAoDmaChSlotNum;
    for (u8chNumb = 0; u8chNumb < E_AO_CH_TOTAL; u8chNumb++)
    {
        eAoCh = _MHAL_AUDIO_AoIfToAoCh(eAoIf & (1 << u8chNumb));
        if (eAoCh != E_AO_CH_NONE)
        {
            ret |= HAL_AUDIO_SetAoPath(eAioDma, nDmaCh, eAoCh, nUseSrc);
        }
    }
    if (ret != 0)
    {
        line = 512;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(519, "%s[%d] enAoDma[%d] nAoDmaChSlotNum[%d] eAoIf[%d]error\n", __FUNCTION__, line, enAoDma, nAoDmaChSlotNum, eAoIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDettachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    return 0;
}

static MI_S32 _MHAL_AUDIO_AoDettachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    MI_S32         ret = 0;
    CHIP_AIO_DMA_e eAioDma;
    AO_CH_e        eAoCh;
    MI_U8          u8chNumb;

    eAioDma = AO_DMA_TO_CHIP(enAoDma);
    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        goto FAIL;
    }
    eAoCh = _MHAL_AUDIO_AoIfToAoCh(eAoIf);
    if (eAoCh == E_AO_CH_NONE)
    {
        goto FAIL;
    }
    for (u8chNumb = 0; u8chNumb < E_AO_CH_TOTAL; u8chNumb++)
    {
        eAoCh = _MHAL_AUDIO_AoIfToAoCh(eAoIf & (1 << u8chNumb));
        if (eAoCh != E_AO_CH_NONE)
        {
            ret |= HAL_AUDIO_AoDetach(eAioDma, eAoCh);
        }
    }
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDirectAttachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    MI_S32               ret;
    MHAL_AO_Dma_e        enAoDma;
    MHAL_AO_IF_e         eAoIf1, eAoIf2;
    MHAL_Direct_Attach_t pDirectAttach;
    MI_S32               line = 0;

    if (nAiDmaChSlotNum != 0)
    {
        line = 680;
        goto FAIL;
    }
    enAoDma = AI_DIRECT_TO_AO_DMA(enAiDma);
    eAoIf1  = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
    eAoIf2  = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
    if (eAiIf != E_MHAL_AI_IF_NONE && eAoIf1 != E_MHAL_AO_IF_NONE && eAoIf2 != E_MHAL_AO_IF_NONE)
    {
        pDirectAttach.eAiIf    = eAiIf;
        pDirectAttach.eAoIf[0] = eAoIf1;
        pDirectAttach.eAoIf[1] = eAoIf2;
        ret                    = _MHAL_AUDIO_DirectAttachCore(&pDirectAttach);
        if (ret != 0)
        {
            line = 719;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(728, "%s[%d] enAiDma[%d] nAiDmaChSlotNum[%d] eAiIf[%d]error\n", __FUNCTION__, line, enAiDma, nAiDmaChSlotNum, eAiIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoDirectAttachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    MI_S32               ret;
    MHAL_AI_Dma_e        enAiDma;
    MHAL_AI_IF_e         eAiIf;
    MHAL_AO_IF_e         eAoIf1, eAoIf2;
    MHAL_Direct_Attach_t pDirectAttach;
    MI_S32               line = 0;

    if (nAoDmaChSlotNum >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        line = 753;
        goto FAIL;
    }
    switch (enAoDma)
    {
        case E_MHAL_AO_DMA_DIRECT_A:
            enAiDma = E_MHAL_AI_DMA_DIRECT_A;
            break;
        case E_MHAL_AO_DMA_DIRECT_B:
            enAiDma = E_MHAL_AI_DMA_DIRECT_B;
            break;
        default:
            line = 772;
            goto FAIL;
    }
    if (nAoDmaChSlotNum == E_MHAL_AO_DMA_CH_SLOT_0)
    {
        eAoIf1 = eAoIf;
        eAoIf2 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
    }
    else
    {
        eAoIf1 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
        eAoIf2 = eAoIf;
    }
    eAiIf = g_pAiDmaStatusList[enAiDma].eAiIf[E_MHAL_AI_DMA_CH_SLOT_0_1];
    if (eAiIf != E_MHAL_AI_IF_NONE && eAoIf1 != E_MHAL_AO_IF_NONE && eAoIf2 != E_MHAL_AO_IF_NONE)
    {
        pDirectAttach.eAiIf    = eAiIf;
        pDirectAttach.eAoIf[0] = eAoIf1;
        pDirectAttach.eAoIf[1] = eAoIf2;
        ret                    = _MHAL_AUDIO_DirectAttachCore(&pDirectAttach);
        if (ret != 0)
        {
            line = 803;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(812, "%s[%d] enAoDma[%d] nAoDmaChSlotNum[%d] eAoIf[%d]error\n", __FUNCTION__, line, enAoDma, nAoDmaChSlotNum, eAoIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDirectDettachCore(MHAL_AI_Dma_e enAiDma, MI_U8 nAiDmaChSlotNum, MHAL_AI_IF_e eAiIf)
{
    MI_S32               ret;
    MHAL_AO_Dma_e        enAoDma;
    MHAL_AO_IF_e         eAoIf1, eAoIf2;
    MHAL_Direct_Attach_t pDirectAttach;
    MI_S32               line = 0;

    if (nAiDmaChSlotNum != 0)
    {
        line = 836;
        goto FAIL;
    }
    switch (enAiDma)
    {
        case E_MHAL_AI_DMA_DIRECT_A:
            enAoDma = E_MHAL_AO_DMA_DIRECT_A;
            break;
        default:
            enAoDma = E_MHAL_AO_DMA_DIRECT_B;
            break;
    }
    eAoIf1                 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
    eAoIf2                 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
    pDirectAttach.eAiIf    = eAiIf;
    pDirectAttach.eAoIf[0] = eAoIf1;
    pDirectAttach.eAoIf[1] = eAoIf2;
    ret                    = _MHAL_AUDIO_DirectDettachCore(&pDirectAttach);
    if (ret != 0)
    {
        line = 872;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(879, "%s[%d] enAiDma[%d] nAiDmaChSlotNum[%d] eAiIf[%d]error\n", __FUNCTION__, line, enAiDma, nAiDmaChSlotNum, eAiIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoDirectDettachCore(MHAL_AO_Dma_e enAoDma, MI_U8 nAoDmaChSlotNum, MHAL_AO_IF_e eAoIf)
{
    MI_S32               ret;
    MHAL_AI_Dma_e        enAiDma;
    MHAL_AI_IF_e         eAiIf;
    MHAL_AO_IF_e         eAoIf1, eAoIf2;
    MHAL_Direct_Attach_t pDirectAttach;
    MI_S32               line = 0;

    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        line = 897;
        goto FAIL;
    }
    if (nAoDmaChSlotNum >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        line = 904;
        goto FAIL;
    }
    switch (enAoDma)
    {
        case E_MHAL_AO_DMA_DIRECT_A:
            enAiDma = E_MHAL_AI_DMA_DIRECT_A;
            break;
        case E_MHAL_AO_DMA_DIRECT_B:
            enAiDma = E_MHAL_AI_DMA_DIRECT_B;
            break;
        default:
            line = 923;
            goto FAIL;
    }
    if (nAoDmaChSlotNum == E_MHAL_AO_DMA_CH_SLOT_0)
    {
        eAoIf1 = eAoIf;
        eAoIf2 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_1];
    }
    else
    {
        eAoIf1 = g_pAoDmaStatusList[enAoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
        eAoIf2 = eAoIf;
    }
    eAiIf                  = g_pAiDmaStatusList[enAiDma].eAiIf[E_MHAL_AI_DMA_CH_SLOT_0_1];
    pDirectAttach.eAiIf    = eAiIf;
    pDirectAttach.eAoIf[0] = eAoIf1;
    pDirectAttach.eAoIf[1] = eAoIf2;
    ret                    = _MHAL_AUDIO_DirectDettachCore(&pDirectAttach);
    if (ret != 0)
    {
        line = 951;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(958, "%s[%d] enAoDma[%d] nAoDmaChSlotNum[%d] eAoIf[%d]error\n", __FUNCTION__, line, enAoDma, nAoDmaChSlotNum, eAoIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_DirectAttachCore(MHAL_Direct_Attach_t *pDirectAttach)
{
    MI_S32  ret = 0;
    MI_S32  i;
    AI_CH_e eAiCh1, eAiCh2;
    AO_CH_e aeAoCh1[AO_CH_MAX], aeAoCh2[AO_CH_MAX];
    MI_U8   nGetNum1 = 0, nGetNum2 = 0;
    MI_S32  line     = 0;

    ret |= _MHAL_AUDIO_AiIfToDevCh(pDirectAttach->eAiIf, &eAiCh1, &eAiCh2);
    ret |= _MHAL_AUDIO_AoIfToDevCh(pDirectAttach->eAoIf[0], aeAoCh1, &nGetNum1);
    ret |= _MHAL_AUDIO_AoIfToDevCh(pDirectAttach->eAoIf[1], aeAoCh2, &nGetNum2);
    if (ret != 0)
    {
        line = 979;
        goto FAIL;
    }
    for (i = 0; i < nGetNum1; i++)
    {
        ret = HAL_AUDIO_SetDirectPath(eAiCh1, aeAoCh1[i]);
        if (ret != 0)
        {
            line = 990;
            goto FAIL;
        }
    }
    for (i = 0; i < nGetNum2; i++)
    {
        ret = HAL_AUDIO_SetDirectPath(eAiCh2, aeAoCh2[i]);
        if (ret != 0)
        {
            line = 1002;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(1010, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_DirectDettachCore(MHAL_Direct_Attach_t *pDirectAttach)
{
    MI_S32  ret = 0;
    MI_S32  i;
    AO_CH_e aeAoCh1[AO_CH_MAX], aeAoCh2[AO_CH_MAX];
    MI_U8   nGetNum1 = 0, nGetNum2 = 0;
    MI_S32  line     = 0;

    ret |= _MHAL_AUDIO_AoIfToDevCh(pDirectAttach->eAoIf[0], aeAoCh1, &nGetNum1);
    ret |= _MHAL_AUDIO_AoIfToDevCh(pDirectAttach->eAoIf[1], aeAoCh2, &nGetNum2);
    if (ret != 0)
    {
        line = 1030;
        goto FAIL;
    }
    for (i = 0; i < nGetNum1; i++)
    {
        ret = HAL_AUDIO_AoDetach(E_CHIP_AIO_DMA_AO_DIRECT_A, aeAoCh1[i]);
        if (ret != 0)
        {
            line = 1040;
            goto FAIL;
        }
    }
    for (i = 0; i < nGetNum2; i++)
    {
        ret = HAL_AUDIO_AoDetach(E_CHIP_AIO_DMA_AO_DIRECT_A, aeAoCh2[i]);
        if (ret != 0)
        {
            line = 1051;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(1059, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_ConfigI2s(MI_U8 u8AioDev, MHAL_AUDIO_I2sCfg_t *pstI2sConfig, MI_BOOL bIsAiDev)
{
    MI_S32         ret;
    AudI2sCfg_t    tI2sCfg;
    CHIP_AIO_I2S_e eI2s;
    MI_S32         line = 0;

    if (bIsAiDev)
    {
        if (u8AioDev != E_AI_DEV_I2S_RX_A)
        {
            line = 1115;
            goto FAIL;
        }
        eI2s = E_CHIP_AIO_I2S_RX_A;
    }
    else
    {
        if (u8AioDev != AO_DEV_I2S_TX_A)
        {
            line = 1125;
            goto FAIL;
        }
        eI2s = E_CHIP_AIO_I2S_TX_A;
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
            AUD_ERR(1161, "in %s, I2S Sample Rate %d  error\n", __FUNCTION__, pstI2sConfig->enRate);
            line = 1162;
            goto FAIL;
    }
    switch (pstI2sConfig->enMode)
    {
        case E_MHAL_AUDIO_MODE_I2S_MASTER:
        case E_MHAL_AUDIO_MODE_TDM_MASTER:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_MASTER;
            if (!IS_VALID_CH_NUM(pstI2sConfig->u16Channels))
            {
                AUD_ERR(1176, "in %s, channel %u  error\n", __FUNCTION__, pstI2sConfig->u16Channels);
                line = 1177;
                goto FAIL;
            }
            break;
        case E_MHAL_AUDIO_MODE_I2S_SLAVE:
        case E_MHAL_AUDIO_MODE_TDM_SLAVE:
            tI2sCfg.enI2sMode = E_AUD_I2S_MODE_TDM;
            tI2sCfg.eMsMode   = E_AUD_I2S_MSMODE_SLAVE;
            if (!IS_VALID_CH_NUM(pstI2sConfig->u16Channels))
            {
                AUD_ERR(1188, "in %s, channel %u  error\n", __FUNCTION__, pstI2sConfig->u16Channels);
                line = 1189;
                goto FAIL;
            }
            break;
        default:
            line = 1;
            goto FAIL;
    }
    if (pstI2sConfig->u16Channels % 2 != 0 && pstI2sConfig->u16Channels != 1)
    {
        AUD_ERR(1200, "in %s, pstI2sConfig->u16Channels = %d  error\n", __FUNCTION__, pstI2sConfig->u16Channels);
        line = 1201;
        goto FAIL;
    }
    tI2sCfg.nChannelNum = pstI2sConfig->u16Channels;
    tI2sCfg.bDetailNeed = pstI2sConfig->bDetailNeed;
    tI2sCfg.bWsFmt      = pstI2sConfig->bWsFmt;
    tI2sCfg.bWsInv      = pstI2sConfig->bWsInv;
    tI2sCfg.nWsWidth    = pstI2sConfig->nWsWidth;
    tI2sCfg.bBckInv     = pstI2sConfig->bBckInv;
    tI2sCfg.nShortFF    = pstI2sConfig->nShortFF;
    ret                 = DRV_AUDIO_ConfigI2s(eI2s, &tI2sCfg);
    if (ret != 0)
    {
        line = 1222;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(1229, "%s[%d] bIsAiDev %d eAioDev %d error\n", __FUNCTION__, line, bIsAiDev, u8AioDev);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiIfEnableByStatus(MHAL_AI_Dma_e enAiDma, MHAL_AI_IF_e eAiIf, MI_BOOL bEn)
{
    MI_S32  ret;
    MI_BOOL bIsDoSetting = FALSE;
    MI_S32  line         = 0;
    MI_S32  dmicSel;
    MI_U8   adcOutSel;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            ret = _MHAL_AUDIO_AiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                line = 1254;
                goto FAIL;
            }
            if (bIsDoSetting == TRUE)
            {
                adcOutSel = (HAL_AUDIO_GetAdcOutSel(E_AI_DEV_ADC_A) & 0xFE) / 2;
                if (adcOutSel >= E_CHIP_AIO_ATOP_TOTAL)
                {
                    line = 1264;
                    goto FAIL;
                }
                ret = DRV_AUDIO_EnableAtop(adcOutSel, bEn);
                if (ret != 0)
                {
                    line = 1271;
                    goto FAIL;
                }
                adcOutSel = (HAL_AUDIO_GetAdcOutSel(E_AI_DEV_ADC_B) & 0xFE) / 2;
                if (adcOutSel >= E_CHIP_AIO_ATOP_TOTAL)
                {
                    line = 1279;
                    goto FAIL;
                }
                ret = DRV_AUDIO_EnableAtop(adcOutSel, bEn);
                if (ret != 0)
                {
                    line = 1286;
                    goto FAIL;
                }
            }
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_DMIC_A_2_3:
        case E_MHAL_AI_IF_DMIC_A_4_5:
        case E_MHAL_AI_IF_DMIC_A_6_7:
            ret = _MHAL_AUDIO_AiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                line = 1345;
                goto FAIL;
            }
            if (bIsDoSetting == TRUE)
            {
                if (eAiIf == E_MHAL_AI_IF_DMIC_A_0_1)
                {
                    dmicSel = E_AUD_MCH_SEL_DMIC01;
                }
                else if (eAiIf == E_MHAL_AI_IF_DMIC_A_2_3)
                {
                    dmicSel = E_AUD_MCH_SEL_DMIC23;
                }
                else if (eAiIf == E_MHAL_AI_IF_DMIC_A_4_5)
                {
                    dmicSel = E_AUD_MCH_SEL_DMIC45;
                }
                else
                {
                    dmicSel = E_AUD_MCH_SEL_DMIC67;
                }
                ret = HAL_AUDIO_DigMicEnable(E_CHIP_AI_DMIC_A, bEn, dmicSel);
                if (ret != 0)
                {
                    line = 1372;
                    goto FAIL;
                }
            }
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
        case E_MHAL_AI_IF_I2S_RX_A_8_9:
        case E_MHAL_AI_IF_I2S_RX_A_10_11:
        case E_MHAL_AI_IF_I2S_RX_A_12_13:
        case E_MHAL_AI_IF_I2S_RX_A_14_15:
            ret = _MHAL_AUDIO_AiCheckIfDoSettingByStatus(eAiIf, bEn, &bIsDoSetting);
            if (ret != 0)
            {
                line = 1397;
                goto FAIL;
            }
            if (bIsDoSetting == TRUE)
            {
                ret = DRV_AUDIO_EnableI2s(E_CHIP_AIO_I2S_RX_A, bEn);
                if (ret != 0)
                {
                    line = 1408;
                    goto FAIL;
                }
            }
            break;
        default:
            break;
    }
    return 0;

FAIL:
    AUD_ERR(1531, "%s[%d] enAiDma %d eAiIf[%d] bEn[%d] error\n", __FUNCTION__, line, enAiDma, eAiIf, bEn);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoIfEnableByStatus(MHAL_AO_Dma_e enAoDma, MHAL_AO_IF_e eAoIf, MI_BOOL bEn)
{
    MI_S32  ret;
    MI_BOOL bIsDoSetting = FALSE;
    MI_S32  line         = 0;

    HAL_AUDIO_SrcMixStatusUpdate();
    if (eAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        ret = _MHAL_AUDIO_AoCheckIfDoSettingByStatus(E_MHAL_AO_IF_DAC_A_0, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            line = 1553;
            goto FAIL;
        }
        if (bIsDoSetting == TRUE)
        {
            ret = DRV_AUDIO_EnableAtop(E_CHIP_AIO_ATOP_DAC_AB, bEn);
            if (ret != 0)
            {
                line = 1564;
                goto FAIL;
            }
        }
    }
    if (eAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        ret = _MHAL_AUDIO_AoCheckIfDoSettingByStatus(E_MHAL_AO_IF_DAC_B_0, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            line = 1574;
            goto FAIL;
        }
        if (bIsDoSetting == TRUE)
        {
            ret = DRV_AUDIO_EnableAtop(E_CHIP_AIO_ATOP_DAC_AB, bEn);
            if (ret != 0)
            {
                line = 1585;
                goto FAIL;
            }
        }
    }
    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        ret = _MHAL_AUDIO_AoCheckIfDoSettingByStatus(E_MHAL_AO_IF_I2S_TX_A_0, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            line = 1695;
            goto FAIL;
        }
        if (bIsDoSetting == TRUE)
        {
            ret = DRV_AUDIO_EnableI2s(E_CHIP_AIO_I2S_TX_A, bEn);
            if (ret != 0)
            {
                line = 1706;
                goto FAIL;
            }
        }
    }
    if (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        ret = _MHAL_AUDIO_AoCheckIfDoSettingByStatus(E_MHAL_AO_IF_I2S_TX_A_1, bEn, &bIsDoSetting);
        if (ret != 0)
        {
            line = 1717;
            goto FAIL;
        }
        if (bIsDoSetting == TRUE)
        {
            ret = DRV_AUDIO_EnableI2s(E_CHIP_AIO_I2S_TX_A, bEn);
            if (ret != 0)
            {
                line = 1728;
                goto FAIL;
            }
        }
    }
    return 0;

FAIL:
    AUD_ERR(1869, "%s[%d] enAoDma %d eAoIf[%d] bEn[%d] error\n", __FUNCTION__, line, enAoDma, eAoIf, bEn);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiIfToDevCh(MHAL_AI_IF_e eAiIf, AI_CH_e *peAiCh1, AI_CH_e *peAiCh2)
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
        default:
            AUD_ERR(2083, "%s[%d] eAiIf[%d] error\n", __FUNCTION__, 2083, eAiIf);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoIfToDevCh(MHAL_AO_IF_e eAoIf, AO_CH_e *peAoCh, MI_U8 *pnGetNum)
{
    int     ret = 0, i;
    MI_U8   u8chNumb = 0;
    AO_CH_e eAoCh;

    for (i = 0; i < E_AO_CH_TOTAL; i++)
    {
        eAoCh = _MHAL_AUDIO_AoIfToAoCh(eAoIf & (1 << i));
        if (eAoCh != E_AO_CH_NONE)
        {
            peAoCh[u8chNumb++] = eAoCh;
        }
    }
    if (u8chNumb >= AO_CH_MAX)
    {
        AUD_ERR(2133, "%s eAoIf %d error\n", __FUNCTION__, eAoIf);
        ret = -1;
    }
    else
    {
        *pnGetNum = u8chNumb;
    }
    return ret;
}

static MI_S32 _MHAL_AUDIO_AiCheckIfDoSettingByStatus(MHAL_AI_IF_e eAiIf, MI_BOOL bEn, MI_BOOL *pbIsDoSetting)
{
    MI_S32  i;
    AI_CH_e eAiChStart = E_AI_CH_ADC_A_0, eAiChEnd = E_AI_CH_ADC_A_0;
    MI_BOOL bIsDoSetting;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            eAiChStart = E_AI_CH_ADC_A_0;
            eAiChEnd   = E_AI_CH_ADC_B_0;
            break;
        case E_MHAL_AI_IF_DMIC_A_0_1:
            eAiChStart = E_AI_CH_DMIC_A_0;
            eAiChEnd   = E_AI_CH_DMIC_A_7;
            break;
        case E_MHAL_AI_IF_ECHO_A_0_1:
            eAiChStart = E_AI_CH_ECHO_A_0;
            eAiChEnd   = E_AI_CH_ECHO_A_1;
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
        case E_MHAL_AI_IF_I2S_RX_A_8_9:
        case E_MHAL_AI_IF_I2S_RX_A_10_11:
        case E_MHAL_AI_IF_I2S_RX_A_12_13:
        case E_MHAL_AI_IF_I2S_RX_A_14_15:
            eAiChStart = E_AI_CH_I2S_RX_A_0;
            eAiChEnd   = E_AI_CH_I2S_RX_A_15;
            break;
        default:
            break;
    }
    if (bEn)
    {
        bIsDoSetting = FALSE;
        for (i = eAiChStart; i <= eAiChEnd; i++)
        {
            if (g_pAiIfStatusList[i].ncAttachedCount != 0)
            {
                bIsDoSetting = TRUE;
                break;
            }
        }
    }
    else
    {
        bIsDoSetting = TRUE;
        for (i = eAiChStart; i <= eAiChEnd; i++)
        {
            if (g_pAiIfStatusList[i].ncAttachedCount != 0)
            {
                bIsDoSetting = FALSE;
                break;
            }
        }
    }
    *pbIsDoSetting = bIsDoSetting;
    return 0;
}

static MI_S32 _MHAL_AUDIO_AoCheckIfDoSettingByStatus(MHAL_AO_IF_e eAoIf, MI_BOOL bEn, MI_BOOL *pbIsDoSetting)
{
    MI_S32  i;
    AO_CH_e eAoChStart, eAoChEnd;
    MI_BOOL bIsDoSetting;
    AO_CH_e eAoCh;

    eAoCh      = _MHAL_AUDIO_AoIfToAoCh(eAoIf);
    eAoChStart = eAoCh;
    eAoChEnd   = eAoCh;
    switch (eAoCh)
    {
        case E_AO_CH_NONE:
            break;
        default:
            if (eAoCh < E_AO_CH_TOTAL - 1)
            {
                eAoChEnd = eAoCh + 1;
            }
            break;
    }
    if (bEn)
    {
        bIsDoSetting = FALSE;
        for (i = eAoChStart; i <= eAoChEnd; i++)
        {
            if (g_pAoIfStatusList[i].ncAttachedCount != 0)
            {
                bIsDoSetting = TRUE;
                break;
            }
        }
    }
    else
    {
        bIsDoSetting = TRUE;
        for (i = eAoChStart; i <= eAoChEnd; i++)
        {
            if (g_pAoIfStatusList[i].ncAttachedCount != 0)
            {
                bIsDoSetting = FALSE;
                break;
            }
        }
    }
    *pbIsDoSetting = bIsDoSetting;
    return 0;
}

static MI_S32 _MHAL_AUDIO_AiEchoCfgByDma(MHAL_AI_Dma_e enAiDma)
{
    MI_S32         ret = 0;
    MI_S32         i;
    MHAL_AI_IF_e   aiIf;
    CHIP_AIO_DMA_e eAioDma;
    SrcParam_t     ptSrcParam;
    MI_S32         line = 0;

    eAioDma                = AI_DMA_TO_CHIP(enAiDma);
    ptSrcParam.nSampleRate = DRV_AUDIO_GetDmaSampleRate(eAioDma);
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        aiIf = g_pAiDmaStatusList[enAiDma].eAiIf[i];
        if (aiIf == E_MHAL_AI_IF_ECHO_A_0_1)
        {
            ret |= HAL_AUDIO_ConfigSrcParam(E_AI_CH_ECHO_A_0, &ptSrcParam);
            ret |= HAL_AUDIO_ConfigSrcParam(E_AI_CH_ECHO_A_1, &ptSrcParam);
            if (ret != 0)
            {
                line = 2493;
                goto FAIL;
            }
        }
    }
    return 0;

FAIL:
    AUD_ERR(2502, "%s[%d] enAiDma %d error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDmicSampleRateCfgByDma(MHAL_AI_Dma_e enAiDma, MI_BOOL *pbIsDigMicNeedUpdate)
{
    MI_S32          ret;
    MI_S32          i;
    CHIP_AI_DMIC_e  eChipDmic;
    MI_S32          line = 0;

    for (i = 0; i < E_CHIP_AI_DMIC_TOTAL; i++)
    {
        if (pbIsDigMicNeedUpdate[i] == TRUE)
        {
            eChipDmic = (CHIP_AI_DMIC_e)i;
            ret       = HAL_AUDIO_ConfigDigMicSampleRate(eChipDmic, g_pAiDmaStatusList[enAiDma].nSampleRate);
            if (ret != 0)
            {
                line = 2523;
                goto FAIL;
            }
        }
    }
    return 0;

FAIL:
    AUD_ERR(2532, "%s[%d] enAiDma %d error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDmicChNumCfg(MI_BOOL *pbIsDigMicNeedUpdate)
{
    MI_S32         ret;
    MI_S32         i, j;
    CHIP_AI_DMIC_e eChipDmic;
    MI_U8          nDmicChNum;
    MI_BOOL        bIsDoSetting;

    for (i = 0; i < E_CHIP_AI_DMIC_TOTAL; i++)
    {
        if (pbIsDigMicNeedUpdate[i] == TRUE)
        {
            eChipDmic    = (CHIP_AI_DMIC_e)i;
            nDmicChNum   = 0;
            bIsDoSetting = FALSE;
            for (j = 0; j < DMIC_CH_NUM; j++)
            {
                if (g_pAiDigMicStatusList[i].anDmicChAttachedCount[j] != 0)
                {
                    nDmicChNum   = j + 1;
                    bIsDoSetting = TRUE;
                }
            }
            if (nDmicChNum == 0)
            {
                bIsDoSetting = TRUE;
            }
            if (bIsDoSetting == TRUE)
            {
                ret = HAL_AUDIO_ConfigDigMicChNum(eChipDmic, nDmicChNum);
                if (ret != 0)
                {
                    AUD_ERR(2572, "%s[%d] eChipDmic %d error\n", __FUNCTION__, 2572, eChipDmic);
                    goto FAIL;
                }
            }
        }
    }
    return 0;

FAIL:
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDmicStatusUpdate(MHAL_AI_IF_e eAiIf, MI_BOOL bEn, MI_BOOL *pbIsDigMicNeedUpdate)
{
    MI_U8 nDmicIdx;
    MI_U8 nChn;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_DMIC_A_0_1:
            nDmicIdx = E_CHIP_AI_DMIC_A;
            nChn     = 0;
            break;
        case E_MHAL_AI_IF_DMIC_A_2_3:
            nDmicIdx = E_CHIP_AI_DMIC_A;
            nChn     = 2;
            break;
        case E_MHAL_AI_IF_DMIC_A_4_5:
            nDmicIdx = E_CHIP_AI_DMIC_A;
            nChn     = 4;
            break;
        case E_MHAL_AI_IF_DMIC_A_6_7:
            nDmicIdx = E_CHIP_AI_DMIC_A;
            nChn     = 6;
            break;
        default:
            return 0;
    }
    if (bEn)
    {
        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn] < DMIC_ATTACH_MAX)
        {
            g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn]++;
        }
        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1] < DMIC_ATTACH_MAX)
        {
            g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1]++;
        }
    }
    else
    {
        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn] == 0)
        {
            AUD_ERR(2641, "%s[%d] eAiIf %d nDmicIdx %d DmicCh %d error\n", __FUNCTION__, 2641, eAiIf, nDmicIdx, nChn);
            goto FAIL;
        }
        g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn]--;
        if (g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1] == 0)
        {
            AUD_ERR(2651, "%s[%d] eAiIf %d nDmicIdx %d DmicCh %d error\n", __FUNCTION__, 2651, eAiIf, nDmicIdx, nChn + 1);
            goto FAIL;
        }
        g_pAiDigMicStatusList[nDmicIdx].anDmicChAttachedCount[nChn + 1]--;
    }
    pbIsDigMicNeedUpdate[nDmicIdx] = TRUE;
    return 0;

FAIL:
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiIfStatusUpdateAndAction(MHAL_AI_IF_e eAiIf, MI_BOOL bIsAttach)
{
    MI_S32  ret;
    AI_CH_e eAiCh1, eAiCh2;
    MI_S32  line = 0;

    if (eAiIf == E_MHAL_AI_IF_NONE)
    {
        goto SUCCESS;
    }
    ret = _MHAL_AUDIO_AiIfToDevCh(eAiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        line = 2682;
        goto FAIL;
    }
    if (bIsAttach == TRUE)
    {
        g_pAiIfStatusList[eAiCh1].ncAttachedCount++;
        g_pAiIfStatusList[eAiCh2].ncAttachedCount++;
    }
    else
    {
        if (g_pAiIfStatusList[eAiCh1].ncAttachedCount == 0)
        {
            line = 2695;
            goto FAIL;
        }
        if (g_pAiIfStatusList[eAiCh2].ncAttachedCount == 0)
        {
            line = 2701;
            goto FAIL;
        }
        g_pAiIfStatusList[eAiCh1].ncAttachedCount--;
        g_pAiIfStatusList[eAiCh2].ncAttachedCount--;
    }

SUCCESS:
    return 0;

FAIL:
    AUD_ERR(2711, "%s[%d] eAoIf %d eAiCh1 %d eAiCh2 %d bIsAttach %d error\n", __FUNCTION__, line, eAiIf, eAiCh1, eAiCh2, bIsAttach);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoIfStatusUpdateAndAction(MHAL_AO_IF_e eAoIf, MI_BOOL bIsAttach)
{
    MI_S32  ret;
    MI_S32  i;
    AO_CH_e aeAoCh[AO_CH_MAX];
    MI_U8   nGetNum = 0;
    MI_S32  line    = 0;

    if (eAoIf == E_MHAL_AO_IF_NONE)
    {
        goto SUCCESS;
    }
    ret = _MHAL_AUDIO_AoIfToDevCh(eAoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        line = 2734;
        goto FAIL;
    }
    if (bIsAttach == TRUE)
    {
        for (i = 0; i < nGetNum; i++)
        {
            g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount++;
            if (g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount == 2)
            {
                ret = HAL_AUDIO_AoIfMultiAttachAction(aeAoCh[i], 2);
                if (ret != 0)
                {
                    line = 2749;
                    goto FAIL;
                }
            }
            else if (g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount > 2)
            {
                AUD_ERR(2755, "%s, g_pAoIfStatusList[%d].ncAttachedCount = %d > 2\n", __FUNCTION__, aeAoCh[i], g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount);
                line = 2757;
                goto FAIL;
            }
        }
    }
    else
    {
        for (i = 0; i < nGetNum; i++)
        {
            g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount--;
            if (g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount < 2)
            {
                ret = HAL_AUDIO_AoIfMultiAttachAction(aeAoCh[i], g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount);
                if (ret != 0)
                {
                    line = 2776;
                    goto FAIL;
                }
            }
            else if (g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount > 2)
            {
                AUD_ERR(2782, "%s, g_pAoIfStatusList[%d].ncAttachedCount = %d > 2\n", __FUNCTION__, aeAoCh[i], g_pAoIfStatusList[aeAoCh[i]].ncAttachedCount);
                line = 2784;
                goto FAIL;
            }
        }
    }

SUCCESS:
    return 0;

FAIL:
    AUD_ERR(2795, "%s[%d] eAoIf %d error\n", __FUNCTION__, line, eAoIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDetachDma(MHAL_AI_Dma_e enAiDma)
{
    MI_S32        ret;
    MI_S32        i;
    MHAL_AI_Dma_e aiDma;
    MHAL_AI_IF_e  aiIf;
    MI_BOOL       aIsDigMicNeedUpdate[E_CHIP_AI_DMIC_TOTAL] = {FALSE};
    MI_S32        line                                      = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        AUD_ERR(2817, "%s[%d] aiDma direct %d error\n", __FUNCTION__, 2817, aiDma);
        line = 2818;
        goto FAIL;
    }
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        aiIf = g_pAiDmaStatusList[aiDma].eAiIf[i];
        if (aiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }
        if (aiDma >= E_MHAL_AI_DMA_DIRECT_A)
        {
            ret = _MHAL_AUDIO_AiDirectDettachCore(aiDma, i, aiIf);
        }
        else
        {
            ret = _MHAL_AUDIO_AiDettachCore(aiDma, i, aiIf);
        }
        if (ret != 0)
        {
            line = 2836;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AiDmicStatusUpdate(aiIf, FALSE, aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            line = 2854;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AiIfStatusUpdateAndAction(aiIf, FALSE);
        if (ret != 0)
        {
            line = 2861;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AiIfEnableByStatus(aiDma, aiIf, FALSE);
        if (ret != 0)
        {
            line = 2869;
            goto FAIL;
        }
        g_pAiDmaStatusList[aiDma].eAiIf[i] = E_MHAL_AI_IF_NONE;
    }
    g_pAiDmaStatusList[aiDma].nAttachedChNum = 0;
    g_pAiDmaStatusList[aiDma].bIsAttached    = FALSE;
    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = _MHAL_AUDIO_AiDmicChNumCfg(aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            line = 2893;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(2901, "%s[%d] enAiDma %d error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoDetachDma(MHAL_AO_Dma_e enAoDma)
{
    MI_S32        ret;
    MI_S32        i;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;
    MI_S32        line = 0;

    aoDma = enAoDma;
    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        aoIf = g_pAoDmaStatusList[aoDma].eAoIf[i];
        if (aoIf == E_MHAL_AO_IF_NONE)
        {
            continue;
        }
        if (aoDma >= E_MHAL_AO_DMA_DIRECT_A)
        {
            ret = _MHAL_AUDIO_AoDirectDettachCore(aoDma, i, aoIf);
        }
        else
        {
            ret = _MHAL_AUDIO_AoDettachCore(aoDma, i, aoIf);
        }
        if (ret != 0)
        {
            line = 2944;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AoIfStatusUpdateAndAction(aoIf, FALSE);
        if (ret != 0)
        {
            line = 2951;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AoIfEnableByStatus(aoDma, aoIf, FALSE);
        if (ret != 0)
        {
            line = 2958;
            goto FAIL;
        }
        g_pAoDmaStatusList[aoDma].eAoIf[i] = E_MHAL_AO_IF_NONE;
    }
    g_pAoDmaStatusList[aoDma].nAttachedChNum = 0;
    g_pAoDmaStatusList[aoDma].bIsAttached    = FALSE;
    return 0;

FAIL:
    AUD_ERR(2973, "%s[%d] enAoDma %d error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_Init(void *pdata)
{
    MI_S32 ret;
    MI_S32 line = 0;

    AUD_DBG(2985, "in %s\n", __FUNCTION__);
    CamOsMutexLock(&gp_tAudInitMutex);
    if (g_nInitialed == 0)
    {
        AUD_DBG(2991, "MHAL_AUDIO_Init \n");
        ret = DRV_AUDIO_Init();
        if (ret != 0)
        {
            CamOsMutexUnlock(&gp_tAudInitMutex);
            line = 2997;
            goto FAIL;
        }
        AUD_DBG(3001, "in %s %d\n", __FUNCTION__, 3001);
    }
    g_nInitialed++;
    CamOsMutexUnlock(&gp_tAudInitMutex);
    return 0;

FAIL:
    AUD_ERR(3022, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_DeInit(void)
{
    MI_S32 ret;
    MI_S32 line = 0;

    AUD_DBG(3032, "in %s\n", __FUNCTION__);
    CamOsMutexLock(&gp_tAudInitMutex);
    if (g_nInitialed == 0)
    {
        CamOsMutexUnlock(&gp_tAudInitMutex);
        return 0;
    }
    g_nInitialed--;
    if (g_nInitialed == 0)
    {
        ret = DRV_AUDIO_DeInit();
        if (ret != 0)
        {
            CamOsMutexUnlock(&gp_tAudInitMutex);
            line = 3052;
            goto FAIL;
        }
        AUD_DBG(3057, "MHAL_AUDIO_DeInit \n");
    }
    CamOsMutexUnlock(&gp_tAudInitMutex);
    return 0;

FAIL:
    AUD_ERR(3067, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiIfSetting(MHAL_AI_IF_e enAiIf, void *pAiSetting)
{
    MI_S32 ret  = 0;
    MI_S32 line = 0;

    switch (enAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
        case E_MHAL_AI_IF_ADC_C_0_D_0:
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_DMIC_A_2_3:
        case E_MHAL_AI_IF_DMIC_A_4_5:
        case E_MHAL_AI_IF_HDMI_A_0_1:
        case E_MHAL_AI_IF_ECHO_A_0_1:
            break;
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_2_3:
        case E_MHAL_AI_IF_I2S_RX_A_4_5:
        case E_MHAL_AI_IF_I2S_RX_A_6_7:
        case E_MHAL_AI_IF_I2S_RX_A_8_9:
        case E_MHAL_AI_IF_I2S_RX_A_10_11:
        case E_MHAL_AI_IF_I2S_RX_A_12_13:
        case E_MHAL_AI_IF_I2S_RX_A_14_15:
            ret = _MHAL_AUDIO_ConfigI2s(E_AI_DEV_I2S_RX_A, (MHAL_AUDIO_I2sCfg_t *)pAiSetting, TRUE);
            break;
        default:
            line = 3134;
            goto FAIL;
    }
    if (ret != 0)
    {
        line = 3141;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3148, "%s[%d] error enAiIf is %d\n", __FUNCTION__, line, enAiIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoIfSetting(MHAL_AO_IF_e enAoIf, void *pAoSetting)
{
    MI_S32 ret  = 0;
    MI_S32 line = 0;

    switch (enAoIf)
    {
        case E_MHAL_AO_IF_DAC_A_0:
        case E_MHAL_AO_IF_DAC_B_0:
        case E_MHAL_AO_IF_DAC_C_0:
        case E_MHAL_AO_IF_DAC_D_0:
        case E_MHAL_AO_IF_HDMI_A_0:
        case E_MHAL_AO_IF_HDMI_A_1:
        case E_MHAL_AO_IF_ECHO_A_0:
        case E_MHAL_AO_IF_ECHO_A_1:
            break;
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            ret = _MHAL_AUDIO_ConfigI2s(AO_DEV_I2S_TX_A, (MHAL_AUDIO_I2sCfg_t *)pAoSetting, FALSE);
            break;
        default:
            line = 3192;
            goto FAIL;
    }
    if (ret != 0)
    {
        line = 3199;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3206, "%s[%d] error enAoIf is %d\n", __FUNCTION__, line, enAoIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiIfGain(MHAL_AI_IF_e enAiIf, MI_S16 s16LeftIfGain, MI_S16 s16RightIfGain)
{
    MI_S32       ret;
    MHAL_AI_IF_e aiIf;
    AI_CH_e      eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0;
    MI_S32       line = 0;

    aiIf = enAiIf;
    ret  = _MHAL_AUDIO_AiIfToDevCh(aiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        line = 3225;
        goto FAIL;
    }
    ret = HAL_AUDIO_AiSetGain(eAiCh1, s16LeftIfGain);
    if (ret != 0)
    {
        line = 3231;
        goto FAIL;
    }
    ret = HAL_AUDIO_AiSetGain(eAiCh2, s16RightIfGain);
    if (ret != 0)
    {
        line = 3238;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3245, "%s[%d] enAiIf %d s8LeftIfGain[%d] s8RightIfGain[%d] error\n", __FUNCTION__, line, enAiIf, s16LeftIfGain, s16RightIfGain);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoIfGain(MHAL_AO_IF_e enAoIf, MI_S16 s16IfGain)
{
    MI_S32       ret;
    MI_S32       i;
    MHAL_AO_IF_e aoIf;
    AO_CH_e      aeAoCh[AO_CH_MAX];
    MI_U8        nGetNum = 0;
    MI_S32       line    = 0;

    aoIf = enAoIf;
    ret  = _MHAL_AUDIO_AoIfToDevCh(aoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        line = 3267;
        goto FAIL;
    }
    for (i = 0; i < nGetNum; i++)
    {
        ret = HAL_AUDIO_AoSetGain(aeAoCh[i], s16IfGain);
        if (ret != 0)
        {
            line = 3277;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(3285, "%s[%d] enAoIf %d s8IfGain[%d] error\n", __FUNCTION__, line, enAoIf, s16IfGain);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiIfMute(MHAL_AI_IF_e enAiIf, MI_BOOL bLeftEnable, MI_BOOL bRightEnable)
{
    MI_S32       ret;
    MHAL_AI_IF_e aiIf;
    AI_CH_e      eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0;
    MI_S32       line = 0;

    aiIf = enAiIf;
    ret  = _MHAL_AUDIO_AiIfToDevCh(aiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        line = 3304;
        goto FAIL;
    }
    ret = HAL_AUDIO_AiSetIfMute(eAiCh1, bLeftEnable);
    if (ret != 0)
    {
        line = 3311;
        goto FAIL;
    }
    ret = HAL_AUDIO_AiSetIfMute(eAiCh2, bRightEnable);
    if (ret != 0)
    {
        line = 3318;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3325, "%s[%d] enAiIf %d error\n", __FUNCTION__, line, enAiIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoIfMute(MHAL_AO_IF_e enAoIf, MI_BOOL bEnable)
{
    MI_S32       ret;
    MI_S32       i;
    MHAL_AO_IF_e aoIf;
    AO_CH_e      aeAoCh[AO_CH_MAX];
    MI_U8        nGetNum = 0;
    MI_S32       line    = 0;

    aoIf = enAoIf;
    ret  = _MHAL_AUDIO_AoIfToDevCh(aoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        line = 3346;
        goto FAIL;
    }
    for (i = 0; i < nGetNum; i++)
    {
        ret = HAL_AUDIO_AoSetIfMute(aeAoCh[i], bEnable);
        if (ret != 0)
        {
            line = 3356;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(3364, "%s[%d] enAoIf %d error\n", __FUNCTION__, line, enAoIf);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDpgaGain(MHAL_AI_Dma_e enAiDma, MI_U8 u8ChId, MI_S16 s16Gain)
{
    MI_S32              ret;
    MHAL_AI_Dma_e       aiDma;
    MHAL_AI_IF_e        aiIf;
    MHAL_AI_DmaChSlot_e aiDmaChSlot;
    AI_CH_e             eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0, eAiCh;
    CHIP_AIO_DMA_e      eAioDma;
    MI_S32              line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 3385;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(3391, "%s, aiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 3392;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    if (u8ChId >= E_MHAL_AI_DMA_CH_SLOT_TOTAL * 2)
    {
        line = 3408;
        goto FAIL;
    }
    aiDmaChSlot = u8ChId / 2;
    aiIf        = g_pAiDmaStatusList[aiDma].eAiIf[aiDmaChSlot];
    ret         = _MHAL_AUDIO_AiIfToDevCh(aiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        line = 3420;
        goto FAIL;
    }
    eAiCh = (u8ChId % 2) ? eAiCh2 : eAiCh1;
    ret = HAL_AUDIO_AiSetDpgaGain(eAioDma, u8ChId, eAiCh, s16Gain);
    if (ret != 0)
    {
        line = 3438;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3445, "%s[%d] enAiDma[%d] u8ChId[%d] s8Gain[%d] error \n", __FUNCTION__, line, enAiDma, u8ChId, s16Gain);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoDpgaGain(MHAL_AO_Dma_e enAoDma, MI_U8 u8ChId, MI_S16 s16Gain, MHAL_AUDIO_GainFading_e enFading)
{
    MI_S32              ret;
    MI_S32              i;
    MHAL_AO_Dma_e       aoDma;
    MHAL_AO_IF_e        aoIf;
    MHAL_AO_DmaChSlot_e aoDmaChSlot;
    CHIP_AIO_DMA_e      eAioDma;
    AO_CH_e             aeAoCh[AO_CH_MAX];
    MI_U8               nGetNum = 0;
    MI_S32              line    = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 3469;
        goto FAIL;
    }
    if (g_pAoDmaStatusList[aoDma].bIsAttached == FALSE)
    {
        AUD_ERR(3475, "%s, aoDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aoDma);
        line = 3476;
        goto FAIL;
    }
    eAioDma     = AO_DMA_TO_CHIP(aoDma);
    aoDmaChSlot = u8ChId;
    if (aoDmaChSlot >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        line = 3492;
        goto FAIL;
    }
    aoIf = g_pAoDmaStatusList[aoDma].eAoIf[aoDmaChSlot];
    ret  = _MHAL_AUDIO_AoIfToDevCh(aoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        line = 3504;
        goto FAIL;
    }
    for (i = 0; i < nGetNum; i++)
    {
        ret = HAL_AUDIO_AoSetDpgaGain(eAioDma, u8ChId, aeAoCh[i], s16Gain, enFading);
        if (ret != 0)
        {
            line = 3513;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(3521, "%s[%d] enAoDma %d u8ChId[%d] s8Gain[%d] enFading[%d] error\n", __FUNCTION__, line, enAoDma, u8ChId, s16Gain, enFading);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiDpgaMute(MHAL_AI_Dma_e enAiDma, MI_U8 u8ChId, MI_BOOL bEnable)
{
    MI_S32              ret;
    MHAL_AI_Dma_e       aiDma;
    MHAL_AI_IF_e        aiIf;
    MHAL_AI_DmaChSlot_e aiDmaChSlot;
    AI_CH_e             eAiCh1 = E_AI_CH_ADC_A_0, eAiCh2 = E_AI_CH_ADC_A_0, eAiCh;
    CHIP_AIO_DMA_e      eAioDma;
    MI_S32              line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 3543;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(3549, "%s, aiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 3550;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    if (u8ChId >= E_MHAL_AI_DMA_CH_SLOT_TOTAL * 2)
    {
        line = 3566;
        goto FAIL;
    }
    aiDmaChSlot = u8ChId / 2;
    aiIf        = g_pAiDmaStatusList[aiDma].eAiIf[aiDmaChSlot];
    ret         = _MHAL_AUDIO_AiIfToDevCh(aiIf, &eAiCh1, &eAiCh2);
    if (ret != 0)
    {
        line = 3578;
        goto FAIL;
    }
    eAiCh = (u8ChId % 2) ? eAiCh2 : eAiCh1;
    ret = HAL_AUDIO_AiSetDpgaMute(eAioDma, u8ChId, eAiCh, bEnable);
    if (ret != 0)
    {
        line = 3596;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3603, "%s[%d] enAiDma %d u8ChId[%d] bEnable[%d] error\n", __FUNCTION__, line, enAiDma, u8ChId, bEnable);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoDpgaMute(MHAL_AO_Dma_e enAoDma, MI_U8 u8ChId, MI_BOOL bEnable, MHAL_AUDIO_GainFading_e enFading)
{
    MI_S32              ret;
    MI_S32              i;
    MHAL_AO_Dma_e       aoDma;
    MHAL_AO_IF_e        aoIf;
    MHAL_AO_DmaChSlot_e aoDmaChSlot;
    CHIP_AIO_DMA_e      eAioDma;
    AO_CH_e             aeAoCh[AO_CH_MAX];
    MI_U8               nGetNum = 0;
    MI_S32              line    = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 3627;
        goto FAIL;
    }
    if (g_pAoDmaStatusList[aoDma].bIsAttached == FALSE)
    {
        AUD_ERR(3633, "%s, aoDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aoDma);
        line = 3634;
        goto FAIL;
    }
    eAioDma     = AO_DMA_TO_CHIP(aoDma);
    aoDmaChSlot = u8ChId;
    if (aoDmaChSlot >= E_MHAL_AO_DMA_CH_SLOT_TOTAL)
    {
        line = 3650;
        goto FAIL;
    }
    aoIf = g_pAoDmaStatusList[aoDma].eAoIf[aoDmaChSlot];
    ret  = _MHAL_AUDIO_AoIfToDevCh(aoIf, aeAoCh, &nGetNum);
    if (ret != 0)
    {
        line = 3662;
        goto FAIL;
    }
    for (i = 0; i < nGetNum; i++)
    {
        ret = HAL_AUDIO_AoSetDpgaMute(eAioDma, u8ChId, aeAoCh[i], bEnable, enFading);
        if (ret != 0)
        {
            line = 3671;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(3679, "%s[%d] enAoDma %d u8ChId[%d] bEnable[%d] error\n", __FUNCTION__, line, enAoDma, u8ChId, bEnable);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiConfig(MHAL_AI_Dma_e enAiDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    MI_S32         ret;
    DmaParam_t     tParam;
    MI_U16         nBitWidth;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        AUD_ERR(3699, "%s[%d] aiDma %d error\n", __FUNCTION__, 3699, aiDma);
        line = 3700;
        goto FAIL;
    }
    eAioDma                               = AI_DMA_TO_CHIP(aiDma);
    g_pAiDmaStatusList[aiDma].nSampleRate = pstDmaConfig->enRate;
    if (aiDma >= E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = DRV_AUDIO_ConfigSrcInputClock(pstDmaConfig->enRate);
        if (ret != 0)
        {
            line = 3713;
            goto FAIL;
        }
        return 0;
    }
    switch (pstDmaConfig->enWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            nBitWidth = 16;
            break;
        default:
            line = 3736;
            goto FAIL;
    }
    tParam.pDmaBuf       = pstDmaConfig->pu8DmaArea;
    tParam.bIsOnlyEvenCh = pstDmaConfig->u8IsOnlyEvenCh;
    tParam.nBufferSize   = pstDmaConfig->u32BufferSize;
    tParam.nPhysDmaAddr  = pstDmaConfig->phyDmaAddr;
    tParam.nChannels     = pstDmaConfig->u16Channels;
    tParam.nPeriodSize   = pstDmaConfig->u32PeriodSize;
    tParam.nBitWidth     = nBitWidth;
    tParam.nSampleRate   = pstDmaConfig->enRate;
    tParam.nInterleaved  = pstDmaConfig->bInterleaved;
    tParam.private       = NULL;
    if (!IS_VALID_CH_NUM(tParam.nChannels))
    {
        AUD_ERR(3755, "%s, enAiDma = %d, AttachedChNum %d not support\n", __FUNCTION__, aiDma, tParam.nChannels);
        line = 3756;
        goto FAIL;
    }
    if (tParam.bIsOnlyEvenCh == TRUE)
    {
        ret = HAL_AUDIO_DmaMonoEnable(eAioDma, TRUE, FALSE);
        if (ret != 0)
        {
            line = 3765;
            goto FAIL;
        }
    }
    else
    {
        ret = HAL_AUDIO_DmaMonoEnable(eAioDma, FALSE, FALSE);
        if (ret != 0)
        {
            line = 3774;
            goto FAIL;
        }
    }
    ret = DRV_AUDIO_ConfigDmaParam(eAioDma, &tParam);
    if (ret != 0)
    {
        line = 3783;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3791, "%s[%d] enAiDma[%d] error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoConfig(MHAL_AO_Dma_e enAoDma, MHAL_AUDIO_PcmCfg_t *pstDmaConfig)
{
    MI_S32         ret;
    DmaParam_t     tParam;
    MI_U16         nBitWidth;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(3812, "%s[%d] aoDma %d error\n", __FUNCTION__, 3812, aoDma);
        line = 3813;
        goto FAIL;
    }
    eAioDma                               = AO_DMA_TO_CHIP(aoDma);
    g_pAoDmaStatusList[aoDma].nSampleRate = pstDmaConfig->enRate;
    if (aoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        HAL_AUDIO_DirectDmaRateSet(pstDmaConfig->enRate);
        DRV_AUDIO_DirectDmaIsOnlyEvenCh(eAioDma, pstDmaConfig->u8IsOnlyEvenCh);
        return 0;
    }
    switch (pstDmaConfig->enWidth)
    {
        case E_MHAL_AUDIO_BITWIDTH_16:
            nBitWidth = 16;
            break;
        default:
            return -1;
    }
    tParam.pDmaBuf       = pstDmaConfig->pu8DmaArea;
    tParam.bIsOnlyEvenCh = pstDmaConfig->u8IsOnlyEvenCh;
    tParam.nBufferSize   = pstDmaConfig->u32BufferSize;
    tParam.nChannels     = pstDmaConfig->u16Channels;
    tParam.nBitWidth     = nBitWidth;
    tParam.nPhysDmaAddr  = pstDmaConfig->phyDmaAddr;
    tParam.nSampleRate   = pstDmaConfig->enRate;
    tParam.private       = NULL;
    tParam.nPeriodSize   = pstDmaConfig->u32PeriodSize;
    tParam.nInterleaved  = pstDmaConfig->bInterleaved;
    if (tParam.bIsOnlyEvenCh == TRUE)
    {
        if (pstDmaConfig->enChMode == E_MHAL_AO_CH_MODE_DOUBLE_MONO)
        {
            ret = HAL_AUDIO_DmaMonoEnable(eAioDma, TRUE, TRUE);
        }
        else
        {
            ret = HAL_AUDIO_DmaMonoEnable(eAioDma, TRUE, FALSE);
        }
        if (ret != 0)
        {
            line = 3876;
            goto FAIL;
        }
    }
    else
    {
        ret = HAL_AUDIO_DmaMonoEnable(eAioDma, FALSE, FALSE);
        if (ret != 0)
        {
            line = 3885;
            goto FAIL;
        }
    }
    ret = HAL_AUDIO_AoSetChannelMode(eAioDma, tParam.bIsOnlyEvenCh, (AudAoChMode_e)pstDmaConfig->enChMode);
    if (ret != 0)
    {
        line = 3893;
        goto FAIL;
    }
    ret = DRV_AUDIO_ConfigDmaParam(eAioDma, &tParam);
    if (ret != 0)
    {
        line = 3901;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3909, "%s[%d] aiDma %d error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiOpen(MHAL_AI_Dma_e enAiDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MHAL_AI_IF_e   eAiIf;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        AUD_ERR(3930, "%s[%d] aiDma %d error\n", __FUNCTION__, 3930, aiDma);
        line = 3931;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    if (aiDma >= E_MHAL_AI_DMA_DIRECT_A)
    {
        eAiIf = g_pAiDmaStatusList[aiDma].eAiIf[E_MHAL_AI_DMA_CH_SLOT_0_1];
        ret   = HAL_AUDIO_AiSetIfSampleRate(eAiIf, eAioDma, g_pAiDmaStatusList[aiDma].nSampleRate);
        if (ret != 0)
        {
            line = 3943;
            goto FAIL;
        }
        return 0;
    }
    ret = DRV_AUDIO_OpenDma(eAioDma);
    if (ret != 0)
    {
        line = 3953;
        goto FAIL;
    }
    ret = DRV_AUDIO_PrepareDma(eAioDma);
    if (ret != 0)
    {
        line = 3961;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(3969, "%s[%d] enAiDma %d error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoOpen(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MHAL_AO_IF_e   eAoIf;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(3988, "%s[%d] aoDma %d error\n", __FUNCTION__, 3988, aoDma);
        line = 3989;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    if (aoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        eAoIf = g_pAoDmaStatusList[aoDma].eAoIf[E_MHAL_AO_DMA_CH_SLOT_0];
        ret   = HAL_AUDIO_AoSetIfSampleRate(eAoIf, g_pAoDmaStatusList[aoDma].nSampleRate);
        if (ret != 0)
        {
            line = 4001;
            goto FAIL;
        }
        return 0;
    }
    ret = DRV_AUDIO_OpenDma(eAioDma);
    if (ret != 0)
    {
        line = 4013;
        goto FAIL;
    }
    ret = DRV_AUDIO_PrepareDma(eAioDma);
    if (ret != 0)
    {
        line = 4021;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4029, "%s[%d] enAoDma %d error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiAttach(MHAL_AI_Attach_t *pAiAttach)
{
    MI_S32         ret;
    MI_S32         i;
    MHAL_AI_Dma_e  aiDma;
    MHAL_AI_IF_e   aiIf;
    MI_BOOL        aIsDigMicNeedUpdate[E_CHIP_AI_DMIC_TOTAL] = {FALSE};
    CHIP_AIO_DMA_e eAioDma;
    AI_ATTACH_t    aiAttach;
    MI_S32         line = 0;

    aiDma = pAiAttach->enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        AUD_ERR(4052, "%s[%d] aiDma %d error\n", __FUNCTION__, 4052, aiDma);
        line = 4053;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        aiIf = pAiAttach->aenAiIf[i];
        if (aiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }
        if (aiDma >= E_MHAL_AI_DMA_DIRECT_A)
        {
            ret = _MHAL_AUDIO_AiDirectAttachCore(aiDma, i, aiIf);
            if (ret != 0)
            {
                line = 4070;
                goto FAIL;
            }
        }
        else
        {
            ret = _MHAL_AUDIO_AiAttachCore(aiDma, i, aiIf);
            if (ret != 0)
            {
                line = 4079;
                goto FAIL;
            }
        }
        ret = HAL_AUDIO_AiSetIfSampleRate(aiIf, eAioDma, g_pAiDmaStatusList[aiDma].nSampleRate);
        if (ret != 0)
        {
            line = 4087;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AiDmicStatusUpdate(aiIf, TRUE, aIsDigMicNeedUpdate);
        if (ret != 0)
        {
            line = 4095;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AiIfStatusUpdateAndAction(aiIf, TRUE);
        if (ret != 0)
        {
            line = 4103;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AiIfEnableByStatus(aiDma, aiIf, TRUE);
        if (ret != 0)
        {
            line = 4111;
            goto FAIL;
        }
        g_pAiDmaStatusList[aiDma].nAttachedChNum = (i + 1) * 2;
        g_pAiDmaStatusList[aiDma].bIsAttached    = TRUE;
        g_pAiDmaStatusList[aiDma].eAiIf[i]       = aiIf;
    }
    ret = _MHAL_AUDIO_AiDmicSampleRateCfgByDma(aiDma, aIsDigMicNeedUpdate);
    if (ret != 0)
    {
        line = 4128;
        goto FAIL;
    }
    ret = _MHAL_AUDIO_AiDmicChNumCfg(aIsDigMicNeedUpdate);
    if (ret != 0)
    {
        line = 4136;
        goto FAIL;
    }
    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = _MHAL_AUDIO_AiEchoCfgByDma(aiDma);
        if (ret != 0)
        {
            line = 4151;
            goto FAIL;
        }
        aiAttach.enAiDma = aiDma;
        for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
        {
            aiAttach.eAiIf[i] = g_pAiDmaStatusList[aiDma].eAiIf[i];
        }
        ret = HAL_AUDIO_AiSetClkRefAndMch(&aiAttach);
        if (ret != 0)
        {
            line = 4166;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(4174, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoAttach(MHAL_AO_Attach_t *pAoAttach)
{
    MI_S32        ret;
    MI_S32        i;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;
    MI_U8         nAoDmaCh;
    AO_ATTACH_t   aoAttach;
    MI_S32        line = 0;
    MI_BOOL       nUseSrc;

    aoDma = pAoAttach->enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(4193, "%s[%d] aoDma %d error\n", __FUNCTION__, 4193, aoDma);
        line = 4194;
        goto FAIL;
    }
    nAoDmaCh = pAoAttach->nAoDmaCh;
    aoIf     = pAoAttach->enAoIf & ~g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh];
    nUseSrc  = pAoAttach->nUseSrc;
    if (aoIf != E_MHAL_AO_IF_NONE)
    {
        if (aoDma >= E_MHAL_AO_DMA_DIRECT_A)
        {
            ret = _MHAL_AUDIO_AoDirectAttachCore(aoDma, nAoDmaCh, aoIf);
        }
        else
        {
            ret = _MHAL_AUDIO_AoAttachCore(aoDma, nAoDmaCh, aoIf, nUseSrc);
        }
        if (ret != 0)
        {
            line = 4219;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AoIfStatusUpdateAndAction(aoIf, TRUE);
        if (ret != 0)
        {
            line = 4226;
            goto FAIL;
        }
        ret = _MHAL_AUDIO_AoIfEnableByStatus(aoDma, aoIf, TRUE);
        if (ret != 0)
        {
            line = 4234;
            goto FAIL;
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
        ret = HAL_AUDIO_AoSetClkRef(&aoAttach);
        if (ret != 0)
        {
            line = 4266;
            goto FAIL;
        }
    }
    return 0;

FAIL:
    AUD_ERR(4274, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoDetach(MHAL_AO_Attach_t *pAoAttach)
{
    MI_S32        ret;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;
    MI_U8         nAoDmaCh = 0;
    MI_S32        line     = 0;
    MI_BOOL       bSetting = FALSE;
    MI_S32        i;
    AO_ATTACH_t   aoAttach;

    aoDma = pAoAttach->enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(4294, "%s[%d] aoDma %d , nAoDmaCh %d error\n", __FUNCTION__, 4294, aoDma, nAoDmaCh);
        line = 4295;
        goto FAIL;
    }
    nAoDmaCh = pAoAttach->nAoDmaCh;
    aoIf     = pAoAttach->enAoIf & g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh];
    if (aoIf == E_MHAL_AO_IF_NONE)
    {
        return 0;
    }
    if (aoDma >= E_MHAL_AO_DMA_DIRECT_A)
    {
        ret = _MHAL_AUDIO_AoDirectDettachCore(aoDma, nAoDmaCh, aoIf);
    }
    else
    {
        ret = _MHAL_AUDIO_AoDettachCore(aoDma, nAoDmaCh, aoIf);
    }
    if (ret != 0)
    {
        line = 4319;
        goto FAIL;
    }
    ret = _MHAL_AUDIO_AoIfStatusUpdateAndAction(aoIf, FALSE);
    if (ret != 0)
    {
        line = 4326;
        goto FAIL;
    }
    ret = _MHAL_AUDIO_AoIfEnableByStatus(aoDma, aoIf, FALSE);
    if (ret != 0)
    {
        line = 4334;
        goto FAIL;
    }
    g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh] &= ~aoIf;
    if (g_pAoDmaStatusList[aoDma].eAoIf[nAoDmaCh] == E_MHAL_AO_IF_NONE)
    {
        if (g_pAoDmaStatusList[aoDma].nAttachedChNum > 0)
        {
            g_pAoDmaStatusList[aoDma].nAttachedChNum--;
            if (g_pAoDmaStatusList[aoDma].nAttachedChNum == 0)
            {
                g_pAoDmaStatusList[aoDma].bIsAttached = FALSE;
            }
        }
        else
        {
            line = 4355;
            goto FAIL;
        }
    }
    aoAttach.enAoDma = aoDma;
    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        aoAttach.eAoIf[i] = aoIf;
    }
    _MHAL_AUDIO_AoCheckIfDoSettingByStatus(aoIf, FALSE, &bSetting);
    if (bSetting)
    {
        HAL_AUDIO_AoSetClkUnRef(&aoAttach);
    }
    return 0;

FAIL:
    AUD_ERR(4376, "%s[%d] error\n", __FUNCTION__, line);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiClose(MHAL_AI_Dma_e enAiDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         line = 0;

    aiDma   = enAiDma;
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    if (aiDma < E_MHAL_AI_DMA_DIRECT_A)
    {
        ret = DRV_AUDIO_CloseDma(eAioDma);
        if (ret != 0)
        {
            line = 4404;
            goto FAIL;
        }
    }
    ret = _MHAL_AUDIO_AiDetachDma(aiDma);
    if (ret != 0)
    {
        line = 4413;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4420, "%s[%d] enAiDma[%d] error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoClose(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(4438, "%s[%d] aoDma %d error\n", __FUNCTION__, 4438, aoDma);
        line = 4439;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    if (aoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        ret = DRV_AUDIO_CloseDma(eAioDma);
        if (ret != 0)
        {
            line = 4455;
            goto FAIL;
        }
    }
    ret = _MHAL_AUDIO_AoDetachDma(aoDma);
    if (ret != 0)
    {
        line = 4464;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4471, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiStart(MHAL_AI_Dma_e enAiDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 4489;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(4496, "%s, enAiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 4497;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    ret = DRV_AUDIO_StartDma(eAioDma);
    if (ret != 0)
    {
        line = 4515;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4522, "%s[%d] enAiDma[%d] error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoStart(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 4540;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret     = 0;
    DRV_AUDIO_DmaIntEnable(eAioDma, FALSE, FALSE);
    if (DRV_AUDIO_IsXrun(eAioDma))
    {
        AUD_WRN(4567, "AO Empty ! prepare before start !!!\n");
        ret |= DRV_AUDIO_PrepareDma(eAioDma);
    }
    ret |= DRV_AUDIO_StartDma(eAioDma);
    if (ret != 0)
    {
        line = 4579;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4586, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiStop(MHAL_AI_Dma_e enAiDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 4604;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(4611, "%s, enAiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 4612;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    ret = DRV_AUDIO_StopDma(eAioDma);
    if (ret != 0)
    {
        line = 4630;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4637, "%s[%d] enAiDma[%d] error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoStop(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 4655;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret = DRV_AUDIO_StopDma(eAioDma);
    if (ret != 0)
    {
        line = 4683;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4690, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiReadData(MHAL_AI_Dma_e enAiDma, void *pRdBuffer, MI_U32 u32Size)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         s32Err;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 4708;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(4715, "%s, enAiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 4716;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    s32Err  = DRV_AUDIO_ReadPcm(eAioDma, pRdBuffer, u32Size);
    return (s32Err < 0) ? -1 : s32Err;

FAIL:
    AUD_ERR(4744, "%s[%d] enAiDma[%d] u32Size[%d] error\n", __FUNCTION__, line, enAiDma, u32Size);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoWriteData(MHAL_AO_Dma_e enAoDma, void *pWrBuffer, MI_U32 u32Size)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         s32Err;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 4762;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    s32Err  = DRV_AUDIO_WritePcm(eAioDma, pWrBuffer, u32Size);
    return (s32Err < 0) ? -1 : s32Err;

FAIL:
    AUD_ERR(4800, "%s[%d] enAoDma[%d] u32Size[%d] error\n", __FUNCTION__, line, enAoDma, u32Size);
    return -1;
}

static MI_BOOL _MHAL_AUDIO_AiIsXrun(MHAL_AI_Dma_e enAiDma)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        AUD_ERR(4815, "%s, enAiDma = %d, is not valid\n", __FUNCTION__, aiDma);
        return FALSE;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(4822, "%s, enAiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        return FALSE;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    if (DRV_AUDIO_IsXrun(eAioDma))
    {
        DRV_AUDIO_PrepareDma(eAioDma);
        return TRUE;
    }
    return FALSE;
}

static MI_BOOL _MHAL_AUDIO_AoIsXrun(MHAL_AO_Dma_e enAoDma)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(4859, "%s, enAiDma = %d, is not valid\n", __FUNCTION__, aoDma);
        return FALSE;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    if (DRV_AUDIO_IsXrun(eAioDma))
    {
        DRV_AUDIO_PrepareDma(eAioDma);
        return TRUE;
    }
    return FALSE;
}

static MI_S32 _MHAL_AUDIO_AiPrepareToRestart(MHAL_AI_Dma_e enAiDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 4907;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(4914, "%s, enAiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 4915;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    ret = DRV_AUDIO_StopDma(eAioDma);
    if (ret != 0)
    {
        line = 4925;
        goto FAIL;
    }
    ret = DRV_AUDIO_PrepareDma(eAioDma);
    if (ret != 0)
    {
        line = 4932;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4939, "%s[%d] enAiDma[%d] error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoPrepareToRestart(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 4956;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret = DRV_AUDIO_StopDma(eAioDma);
    if (ret != 0)
    {
        line = 4979;
        goto FAIL;
    }
    ret = DRV_AUDIO_PrepareDma(eAioDma);
    if (ret != 0)
    {
        line = 4986;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(4993, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiGetCurrDataLen(MHAL_AI_Dma_e enAiDma, MI_U32 *len)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AI_Dma_e  aiDma;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        line = 5010;
        goto FAIL;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        AUD_ERR(5017, "%s, enAiDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aiDma);
        line = 5018;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    ret = DRV_AUDIO_GetBufCurrDataLen(eAioDma, len);
    if (ret != 0)
    {
        line = 5027;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5034, "%s[%d] enAiDma[%d] error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoGetCurrDataLen(MHAL_AO_Dma_e enAoDma, MI_U32 *len)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 5051;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret = DRV_AUDIO_GetBufCurrDataLen(eAioDma, len);
    if (ret != 0)
    {
        line = 5070;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5077, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_BOOL _MHAL_AUDIO_AiIsDmaFree(MHAL_AI_Dma_e enAiDma)
{
    MHAL_AI_Dma_e aiDma;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return FALSE;
    }
    if (g_pAiDmaStatusList[aiDma].bIsAttached == FALSE)
    {
        return FALSE;
    }
    return TRUE;
}

static MI_BOOL _MHAL_AUDIO_AoIsDmaFree(MHAL_AO_Dma_e enAoDma)
{
    MHAL_AO_Dma_e aoDma;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return FALSE;
    }
    if (g_pAoDmaStatusList[aoDma].bIsAttached == FALSE)
    {
        return FALSE;
    }
    return TRUE;
}

static MI_S32 _MHAL_AUDIO_AoPause(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 5138;
        goto FAIL;
    }
    if (g_pAoDmaStatusList[aoDma].bIsAttached == FALSE)
    {
        AUD_ERR(5145, "%s, enAoDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aoDma);
        line = 5146;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret = DRV_AUDIO_PauseDma(eAioDma);
    if (ret != 0)
    {
        line = 5156;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5163, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoResume(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 5180;
        goto FAIL;
    }
    if (g_pAoDmaStatusList[aoDma].bIsAttached == FALSE)
    {
        AUD_ERR(5187, "%s, enAoDma = %d, bIsAttached = FALSE\n", __FUNCTION__, aoDma);
        line = 5188;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret = DRV_AUDIO_ResumeDma(eAioDma);
    if (ret != 0)
    {
        line = 5198;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5205, "%s[%d] enAoDma[%d] error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoMixerSetting(MHAL_AO_Dma_e enAoDma, MHAL_AO_IF_e enAoIf, MHAL_AUDIO_MixerCfg_t *pstMixerConfig)
{
    return 0;
}

static MI_S32 _MHAL_AUDIO_AoSetChannelMode(MHAL_AO_Dma_e enAoDma, MHAL_AO_ChMode_e enChMode)
{
    MI_S32         ret;
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        line = 5277;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    ret     = DRV_AUDIO_AoSetChannelModeDynamic(eAioDma, (AudAoChMode_e)enChMode);
    if (ret != 0)
    {
        line = 5286;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5293, "%s[%d] Ao %d SetChannelMode[%d] error\n", __FUNCTION__, line, enAoDma, enChMode);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiSetIntCallBackConfig(MHAL_AI_Dma_e enAiDma, MHAL_AUDIO_IntCallBackConfig_t *pstIntCbCfg)
{
    MHAL_AI_Dma_e  aiDma;
    CHIP_AIO_DMA_e eAioDma;
    MI_S32         line = 0;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        AUD_ERR(5308, "%s[%d] aiDma %d error\n", __FUNCTION__, 5308, aiDma);
        line = 5309;
        goto FAIL;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE)
    {
        HAL_AUDIO_DmaThdIntEnable(eAioDma, TRUE);
        g_aRuntimeData[eAioDma].dmaThdCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaThdPar = pstIntCbCfg->pParam;
    }
    else if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_AI_XRUN)
    {
        g_aRuntimeData[eAioDma].dmaXrunCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaXrunPar = pstIntCbCfg->pParam;
    }
    return 0;

FAIL:
    AUD_ERR(5330, "%s[%d] enAiDma %d error\n", __FUNCTION__, line, enAiDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AoSetIntCallBackConfig(MHAL_AO_Dma_e enAoDma, MHAL_AUDIO_IntCallBackConfig_t *pstIntCbCfg)
{
    CHIP_AIO_DMA_e eAioDma;
    MHAL_AO_Dma_e  aoDma;
    MI_S32         line = 0;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        AUD_ERR(5345, "%s[%d] aoDma %d error\n", __FUNCTION__, 5345, aoDma);
        line = 5346;
        goto FAIL;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE)
    {
        HAL_AUDIO_DmaThdIntEnable(eAioDma, TRUE);
        g_aRuntimeData[eAioDma].dmaThdCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaThdPar = pstIntCbCfg->pParam;
    }
    else if (pstIntCbCfg->enType == E_MHAL_AUDIO_INT_CALLBACK_AO_XRUN)
    {
        g_aRuntimeData[eAioDma].dmaXrunCb   = pstIntCbCfg->pFunc;
        g_aRuntimeData[eAioDma].pDmaXrunPar = pstIntCbCfg->pParam;
    }
    return 0;

FAIL:
    AUD_ERR(5367, "%s[%d] aoDma %d error\n", __FUNCTION__, line, enAoDma);
    return -1;
}

static MI_S32 _MHAL_AUDIO_AiI2sRxChSwap(MHAL_AI_IF_e enAiIf, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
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
            HAL_AUDIO_I2sDynamicChSwap(E_CHIP_AIO_I2S_RX_A, nSwap_0_2, nSwap_0_4, nSwap_L_R, nSwap_0_8);
            break;
        default:
            break;
    }
    return 0;
}

static MI_S32 _MHAL_AUDIO_SetMicHpf(MHAL_AI_IF_e enAiIf, MI_U16 nHpfFreq)
{
    AudHpfDev_e eHfpDev;

    switch (enAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
        case E_MHAL_AI_IF_DMIC_A_0_1:
            eHfpDev = E_AUD_HPF_ADC1;
            break;
        default:
            return -1;
    }
    HAL_AUDIO_DtsSetHpf(eHfpDev, nHpfFreq, nHpfFreq ? TRUE : FALSE);
    return 0;
}

static void _MHAL_AUDIO_WdmaStatus(MHAL_AI_Dma_e enAiDma)
{
    MI_S32        i;
    MI_U32        dataLen = 0;
    MI_U16        nDmaHwAddr;
    PcmDmaData_t *ptDmaData;

    if (enAiDma == E_MHAL_AI_DMA_A)
    {
        ptDmaData = (PcmDmaData_t *)g_aRuntimeData[E_CHIP_AIO_DMA_AI_A].pPrivateData;
    }
    else if (enAiDma == E_MHAL_AI_DMA_B)
    {
        ptDmaData = (PcmDmaData_t *)g_aRuntimeData[E_CHIP_AIO_DMA_AI_B].pPrivateData;
    }
    else
    {
        CamOsPrintf("WDMA ID Unknown\n");
        return;
    }
    CamOsPrintf("------------------------\n");
    CamOsPrintf("WDMA ID is %d\n", enAiDma);
    CamOsPrintf("AttachedChNum is %d\n", g_pAiDmaStatusList[enAiDma].nAttachedChNum);
    CamOsPrintf("SampleRate is %d \n", g_pAiDmaStatusList[enAiDma].nSampleRate);
    CamOsPrintf("bIsAttached is %d \n", g_pAiDmaStatusList[enAiDma].bIsAttached);
    if (g_aRuntimeData[enAiDma].nStatus == PCM_STATUS_RUNNING)
    {
        CamOsPrintf("buffer size is 0x%lx \n", ptDmaData->tBufSize);
        CamOsPrintf("period size is 0x%lx \n", ptDmaData->tPeriodSize);
        g_stMhalAudioInternalApi.pMHAL_AUDIO_AI_GetCurrDataLen(enAiDma, &dataLen);
        nDmaHwAddr = HAL_AUDIO_DmaGetWDMAHwAddr(AI_DMA_TO_CHIP(enAiDma));
        CamOsPrintf("Level Count is %d \n", dataLen);
        CamOsPrintf("SW Read Point is 0x%lx \n", ptDmaData->tApplPtr);
        nDmaHwAddr = nDmaHwAddr * 4;
        CamOsPrintf("HW Point is 0x%x \n", nDmaHwAddr);
    }
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        CamOsPrintf("interface%d is %d \n", i, g_pAiDmaStatusList[enAiDma].eAiIf[i]);
    }
    CamOsPrintf("------------------------\n\n");
}

static void _MHAL_AUDIO_WdmaMsgGet(MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    CHIP_AIO_DMA_e    eAioDma;
    PcmDmaData_t     *ptDmaData;
    PcmRuntimeData_t *pRtd;

    if (uDebugMsg->stDmaConfig.u32DmaId >= E_MHAL_AI_DMA_TOTAL)
    {
        uDebugMsg->stDmaConfig.bIsActive = FALSE;
        return;
    }
    eAioDma = AI_DMA_TO_CHIP(uDebugMsg->stDmaConfig.u32DmaId);
    pRtd    = &g_aRuntimeData[eAioDma];
    if (pRtd->nStatus == PCM_STATUS_RUNNING && pRtd->pPrivateData != NULL)
    {
        ptDmaData                            = (PcmDmaData_t *)pRtd->pPrivateData;
        uDebugMsg->stDmaConfig.bIsActive     = TRUE;
        uDebugMsg->stDmaConfig.u32BufferSize = ptDmaData->tBufSize * (pRtd->nHwFrameBits / 8);
        uDebugMsg->stDmaConfig.u32ReadPos    = ptDmaData->tApplPtr * (pRtd->nHwFrameBits / 8);
        uDebugMsg->stDmaConfig.u32WritePos   = HAL_AUDIO_DmaGetWDMAHwAddr(eAioDma);
        g_stMhalAudioInternalApi.pMHAL_AUDIO_AI_GetCurrDataLen(uDebugMsg->stDmaConfig.u32DmaId, &uDebugMsg->stDmaConfig.u32LevelCnt);
        uDebugMsg->stDmaConfig.u32LocalFifoCnt = pRtd->u32LocalFifoCnt;
        uDebugMsg->stDmaConfig.u32PeriodIrqCnt = pRtd->u32PeriodIrqCnt;
        uDebugMsg->stDmaConfig.u32XrunIrqCnt   = pRtd->u32XrunIrqCnt;
    }
    else
    {
        uDebugMsg->stDmaConfig.bIsActive = FALSE;
    }
}

static MI_S32 _MHAL_AUDIO_AiAdjustRate(MHAL_AI_Dma_e enAiDma, MI_S32 s32SampleOffset, MI_U8 nPowerThr)
{
    MHAL_AI_Dma_e  aiDma;
    CHIP_AIO_DMA_e eAioDma;

    aiDma = enAiDma;
    if (aiDma >= E_MHAL_AI_DMA_TOTAL)
    {
        return -1;
    }
    eAioDma = AI_DMA_TO_CHIP(aiDma);
    HAL_AUDIO_AdjustDmaSampleRate(eAioDma, s32SampleOffset, nPowerThr);
    return 0;
}

static MI_S32 _MHAL_AUDIO_AiDmicBckExtMode(MI_BOOL Enable)
{
    HAL_AUDIO_DtsDmicBckExtMode(Enable);
    return 0;
}

static MI_S32 _MHAL_AUDIO_AoI2sTxChSwap(MHAL_AO_IF_e enAoIf, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    switch (enAoIf)
    {
        case E_MHAL_AO_IF_I2S_TX_A_0:
        case E_MHAL_AO_IF_I2S_TX_A_1:
            HAL_AUDIO_I2sDynamicChSwap(E_CHIP_AIO_I2S_TX_A, nSwap_0_2, nSwap_0_4, nSwap_L_R, nSwap_0_8);
            break;
        default:
            break;
    }
    return 0;
}

static void _MHAL_AUDIO_RdmaStatus(MHAL_AO_Dma_e enAoDma)
{
    MI_S32         i;
    MI_U32         dataLen = 0;
    MI_U16         nDmaHwAddr;
    PcmDmaData_t  *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[E_CHIP_AIO_DMA_AO_A].pPrivateData;
    CHIP_AIO_DMA_e eAioDma;

    if (enAoDma != E_MHAL_AO_DMA_A)
    {
        CamOsPrintf("RDMA ID Unknown\n");
        return;
    }
    CamOsPrintf("------------------------\n");
    CamOsPrintf("RDMA ID is %d\n", enAoDma);
    CamOsPrintf("AttachedChNum is %d\n", g_pAoDmaStatusList[enAoDma].nAttachedChNum);
    CamOsPrintf("SampleRate is %d \n", g_pAoDmaStatusList[enAoDma].nSampleRate);
    CamOsPrintf("bIsAttached is %d \n", g_pAoDmaStatusList[enAoDma].bIsAttached);
    if (g_aRuntimeData[E_CHIP_AIO_DMA_AO_A].nStatus == PCM_STATUS_RUNNING)
    {
        CamOsPrintf("buffer size is 0x%lx \n", ptDmaData->tBufSize);
        CamOsPrintf("period size is 0x%lx \n", ptDmaData->tPeriodSize);
        g_stMhalAudioInternalApi.pMHAL_AUDIO_AO_GetCurrDataLen(enAoDma, &dataLen);
        eAioDma    = AO_DMA_TO_CHIP(enAoDma);
        nDmaHwAddr = HAL_AUDIO_DmaGetRDMAHwAddr(eAioDma);
        CamOsPrintf("Level Count is %d \n", dataLen);
        CamOsPrintf("SW Write Point is 0x%lx \n", ptDmaData->tApplPtr);
        nDmaHwAddr = nDmaHwAddr * 4;
        CamOsPrintf("HW Point is 0x%x \n", nDmaHwAddr);
    }
    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        CamOsPrintf("interface%d is %d \n", i, g_pAoDmaStatusList[enAoDma].eAoIf[i]);
    }
    CamOsPrintf("------------------------\n\n");
}

static void _MHAL_AUDIO_RdmaMsgGet(MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    CHIP_AIO_DMA_e    eAioDma;
    PcmDmaData_t     *ptDmaData;
    PcmRuntimeData_t *pRtd;

    if (uDebugMsg->stDmaConfig.u32DmaId >= E_MHAL_AO_DMA_TOTAL)
    {
        uDebugMsg->stDmaConfig.bIsActive = FALSE;
        return;
    }
    eAioDma = AO_DMA_TO_CHIP(uDebugMsg->stDmaConfig.u32DmaId);
    pRtd    = &g_aRuntimeData[eAioDma];
    if (pRtd->nStatus == PCM_STATUS_RUNNING && pRtd->pPrivateData != NULL)
    {
        ptDmaData                            = (PcmDmaData_t *)pRtd->pPrivateData;
        uDebugMsg->stDmaConfig.bIsActive     = TRUE;
        uDebugMsg->stDmaConfig.u32BufferSize = ptDmaData->tBufSize * (pRtd->nHwFrameBits / 8);
        uDebugMsg->stDmaConfig.u32ReadPos    = ptDmaData->tApplPtr * (pRtd->nHwFrameBits / 8);
        uDebugMsg->stDmaConfig.u32WritePos   = HAL_AUDIO_DmaGetRDMAHwAddr(eAioDma);
        g_stMhalAudioInternalApi.pMHAL_AUDIO_AO_GetCurrDataLen(uDebugMsg->stDmaConfig.u32DmaId, &uDebugMsg->stDmaConfig.u32LevelCnt);
        uDebugMsg->stDmaConfig.u32LocalFifoCnt = pRtd->u32LocalFifoCnt;
        uDebugMsg->stDmaConfig.u32PeriodIrqCnt = pRtd->u32PeriodIrqCnt;
        uDebugMsg->stDmaConfig.u32XrunIrqCnt   = pRtd->u32XrunIrqCnt;
    }
    else
    {
        uDebugMsg->stDmaConfig.bIsActive = FALSE;
    }
}

static void _MHAL_AUDIO_SrcMsgGet(MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    MI_U32 nAoId = AO_DMA_TO_CHIP(uDebugMsg->stSrcConfig.u32DmaId);

    HAL_AUDIO_GetAoPathInfo(nAoId, uDebugMsg->stSrcConfig.lsLeft, &uDebugMsg->stSrcConfig.nMixId, &uDebugMsg->stSrcConfig.nMuxId,
                            &uDebugMsg->stSrcConfig.nSrcUse);
    HAL_AUDIO_GetAoSrcMixInfo(uDebugMsg->stSrcConfig.nMixId, &uDebugMsg->stSrcConfig.nMixFrom, &uDebugMsg->stSrcConfig.nMixTo);
}

static MI_S32 _MHAL_AUDIO_AoAdjustRate(MHAL_AO_Dma_e enAoDma, MI_S32 s32SampleOffset, MI_U8 nPowerThr)
{
    MHAL_AO_Dma_e  aoDma;
    CHIP_AIO_DMA_e eAioDma;

    aoDma = enAoDma;
    if (aoDma >= E_MHAL_AO_DMA_TOTAL)
    {
        return -1;
    }
    eAioDma = AO_DMA_TO_CHIP(aoDma);
    HAL_AUDIO_AdjustDmaSampleRate(eAioDma, s32SampleOffset, nPowerThr);
    return 0;
}

static MI_S32 _MHAL_AUDIO_SineGenStart(MHAL_SineGen_e enSineGen, MHAL_SineGen_Cfg_t *pstSineGenConfig)
{
    MI_S32              ret;
    MHAL_SineGen_Freq_e enFreq;
    MI_S8               s8Gain;
    MI_S32              line = 0;

    enFreq = pstSineGenConfig->enFreq;
    s8Gain = pstSineGenConfig->s8Gain;
    ret    = HAL_AUDIO_DmaSineGenSetting(enSineGen, enFreq, s8Gain);
    if (ret != 0)
    {
        line = 5646;
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaSineGenEnable(enSineGen, TRUE);
    if (ret != 0)
    {
        line = 5653;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5660, "%s[%d] enSineGen[%d] error\n", __FUNCTION__, line, enSineGen);
    return -1;
}

static MI_S32 _MHAL_AUDIO_SineGenStop(MHAL_SineGen_e enSineGen)
{
    MI_S32 ret;
    MI_S32 line = 0;

    ret = HAL_AUDIO_DmaSineGenEnable(enSineGen, FALSE);
    if (ret != 0)
    {
        line = 5673;
        goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(5680, "%s[%d] enSineGen[%d] error\n", __FUNCTION__, line, enSineGen);
    return -1;
}

static void _MHAL_AUDIO_I2sMsgGet(MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    MI_U32 nStart = uDebugMsg->stI2sConfig.bIsI2sRx ? E_CHIP_AIO_I2S_RX_START : E_CHIP_AIO_I2S_TX_START;
    MI_U32 nEnd   = uDebugMsg->stI2sConfig.bIsI2sRx ? E_CHIP_AIO_I2S_RX_END : E_CHIP_AIO_I2S_TX_END;

    if (uDebugMsg->stI2sConfig.u8I2sId > nEnd - nStart)
    {
        uDebugMsg->stI2sConfig.bIsActive = FALSE;
        return;
    }
    HAL_AUDIO_I2sGetStatus(uDebugMsg->stI2sConfig.u8I2sId + nStart, &uDebugMsg->stI2sConfig);
}

static void _MHAL_AUDIO_TdmMsgGet(MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    HAL_AUDIO_TdmGetStatus(&uDebugMsg->stDtsConfig);
}

static void _MHAL_AUDIO_ClkMsgGet(MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    HAL_AUDIO_ClkGetStatus(&uDebugMsg->stClkConfig);
}

static void _MHAL_AUDIO_DebugMsgGet(MHAL_Msg_Module_e enMsgModule, MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    switch (enMsgModule)
    {
        case E_MHAL_DEBUG_MODULE_RDMA:
            _MHAL_AUDIO_RdmaMsgGet(uDebugMsg);
            break;
        case E_MHAL_DEBUG_MODULE_WDMA:
            _MHAL_AUDIO_WdmaMsgGet(uDebugMsg);
            break;
        case E_MHAL_DEBUG_MODULE_CLK:
            _MHAL_AUDIO_ClkMsgGet(uDebugMsg);
            break;
        case E_MHAL_DEBUG_MODULE_I2S:
            _MHAL_AUDIO_I2sMsgGet(uDebugMsg);
            break;
        case E_MHAL_DEBUG_MODULE_DTS:
            _MHAL_AUDIO_TdmMsgGet(uDebugMsg);
            break;
        case E_MHAL_DEBUG_MODULE_SRC:
            _MHAL_AUDIO_SrcMsgGet(uDebugMsg);
            break;
        default:
            break;
    }
}

static void _MHAL_AUDIO_DebugMsgProc(MHAL_Msg_Module_e enMsgModule, MHAL_Msg_Proc_e enMsgProc, MHAL_AUDIO_DebugMsg_t *uDebugMsg)
{
    switch (enMsgProc)
    {
        case E_MHAL_DEBUG_MSG_GET:
            _MHAL_AUDIO_DebugMsgGet(enMsgModule, uDebugMsg);
            break;
        default:
            break;
    }
}

static MI_S32 _MHAL_AUDIO_SetDtsValue(const char *key, MI_U32 value)
{
    return HAL_AUDIO_SetDtsValue(key, value);
}

static MI_S32 _MHAL_AUDIO_SetDtsValues(const char *key, MI_U8 index, MI_U32 value)
{
    return 0;
}

static void _MHAL_AUDIO_SetDebugLevel(MI_U32 nDebugLevel)
{
    g_debugSwitch = nDebugLevel;
}

static void _MHAL_AUDIO_Resume(void)
{
    if (g_mhalIsSuspend == 1)
    {
        DRV_AUDIO_Resume();
        g_mhalIsSuspend--;
    }
}

static void _MHAL_AUDIO_Suspend(void)
{
    if (g_mhalIsSuspend == 0)
    {
        DRV_AUDIO_Suspend();
        g_mhalIsSuspend++;
    }
}

void MHAL_AUDIO_ModuleInit(void)
{
    if (g_nModuleInitialed == 0)
    {
        CamOsMutexInit(&gp_tAudInitMutex);
    }
    g_nModuleInitialed++;
}

void MHAL_AUDIO_ModuleDeInit(void)
{
    if (g_nModuleInitialed == 1)
    {
        CamOsMutexDestroy(&gp_tAudInitMutex);
    }
    g_nModuleInitialed--;
}

MHAL_AUDIO_InternalApi_t g_stMhalAudioInternalApi = {
    .pMHAL_AUDIO_Init                    = _MHAL_AUDIO_Init,
    .pMHAL_AUDIO_DeInit                  = _MHAL_AUDIO_DeInit,
    .pMHAL_AUDIO_AI_If_Setting           = _MHAL_AUDIO_AiIfSetting,
    .pMHAL_AUDIO_AO_If_Setting           = _MHAL_AUDIO_AoIfSetting,
    .pMHAL_AUDIO_AI_If_Gain              = _MHAL_AUDIO_AiIfGain,
    .pMHAL_AUDIO_AO_If_Gain              = _MHAL_AUDIO_AoIfGain,
    .pMHAL_AUDIO_AI_If_Mute              = _MHAL_AUDIO_AiIfMute,
    .pMHAL_AUDIO_AO_If_Mute              = _MHAL_AUDIO_AoIfMute,
    .pMHAL_AUDIO_AI_Dpga_Gain            = _MHAL_AUDIO_AiDpgaGain,
    .pMHAL_AUDIO_AO_Dpga_Gain            = _MHAL_AUDIO_AoDpgaGain,
    .pMHAL_AUDIO_AI_Dpga_Mute            = _MHAL_AUDIO_AiDpgaMute,
    .pMHAL_AUDIO_AO_Dpga_Mute            = _MHAL_AUDIO_AoDpgaMute,
    .pMHAL_AUDIO_AI_Config               = _MHAL_AUDIO_AiConfig,
    .pMHAL_AUDIO_AO_Config               = _MHAL_AUDIO_AoConfig,
    .pMHAL_AUDIO_AI_Open                 = _MHAL_AUDIO_AiOpen,
    .pMHAL_AUDIO_AO_Open                 = _MHAL_AUDIO_AoOpen,
    .pMHAL_AUDIO_AI_Attach               = _MHAL_AUDIO_AiAttach,
    .pMHAL_AUDIO_AO_Attach               = _MHAL_AUDIO_AoAttach,
    .pMHAL_AUDIO_AO_Detach               = _MHAL_AUDIO_AoDetach,
    .pMHAL_AUDIO_AI_Close                = _MHAL_AUDIO_AiClose,
    .pMHAL_AUDIO_AO_Close                = _MHAL_AUDIO_AoClose,
    .pMHAL_AUDIO_AI_Start                = _MHAL_AUDIO_AiStart,
    .pMHAL_AUDIO_AO_Start                = _MHAL_AUDIO_AoStart,
    .pMHAL_AUDIO_AI_Stop                 = _MHAL_AUDIO_AiStop,
    .pMHAL_AUDIO_AO_Stop                 = _MHAL_AUDIO_AoStop,
    .pMHAL_AUDIO_AI_Read_Data            = _MHAL_AUDIO_AiReadData,
    .pMHAL_AUDIO_AO_Write_Data           = _MHAL_AUDIO_AoWriteData,
    .pMHAL_AUDIO_AI_IsXrun               = _MHAL_AUDIO_AiIsXrun,
    .pMHAL_AUDIO_AO_IsXrun               = _MHAL_AUDIO_AoIsXrun,
    .pMHAL_AUDIO_AI_PrepareToRestart     = _MHAL_AUDIO_AiPrepareToRestart,
    .pMHAL_AUDIO_AO_PrepareToRestart     = _MHAL_AUDIO_AoPrepareToRestart,
    .pMHAL_AUDIO_AI_GetCurrDataLen       = _MHAL_AUDIO_AiGetCurrDataLen,
    .pMHAL_AUDIO_AO_GetCurrDataLen       = _MHAL_AUDIO_AoGetCurrDataLen,
    .pMHAL_AUDIO_AI_IsDmaFree            = _MHAL_AUDIO_AiIsDmaFree,
    .pMHAL_AUDIO_AO_IsDmaFree            = _MHAL_AUDIO_AoIsDmaFree,
    .pMHAL_AUDIO_AO_Pause                = _MHAL_AUDIO_AoPause,
    .pMHAL_AUDIO_AO_Resume               = _MHAL_AUDIO_AoResume,
    .pMHAL_AUDIO_AO_SetChannelMode       = _MHAL_AUDIO_AoSetChannelMode,
    .pMHAL_AUDIO_AO_Mixer_Setting        = _MHAL_AUDIO_AoMixerSetting,
    .pMHAL_AUDIO_AI_SetIntCallBackConfig = _MHAL_AUDIO_AiSetIntCallBackConfig,
    .pMHAL_AUDIO_AO_SetIntCallBackConfig = _MHAL_AUDIO_AoSetIntCallBackConfig,
    .pMHAL_AUDIO_I2sTxChSwap             = _MHAL_AUDIO_AoI2sTxChSwap,
    .pMHAL_AUDIO_RdmaStatus              = _MHAL_AUDIO_RdmaStatus,
    .pMhal_AUDIO_Ao_Adjust_Rate          = _MHAL_AUDIO_AoAdjustRate,
    .pMHAL_AUDIO_DmicBckExtMode          = _MHAL_AUDIO_AiDmicBckExtMode,
    .pMHAL_AUDIO_I2sRxChSwap             = _MHAL_AUDIO_AiI2sRxChSwap,
    .pMHAL_AUDIO_WdmaStatus              = _MHAL_AUDIO_WdmaStatus,
    .pMHAL_AUDIO_SetMicHpf               = _MHAL_AUDIO_SetMicHpf,
    .pMhal_AUDIO_Ai_Adjust_Rate          = _MHAL_AUDIO_AiAdjustRate,
    .pMHAL_AUDIO_Debug_Msg_Proc          = _MHAL_AUDIO_DebugMsgProc,
    .pMHAL_AUDIO_SineGen_Start           = _MHAL_AUDIO_SineGenStart,
    .pMHAL_AUDIO_SineGen_Stop            = _MHAL_AUDIO_SineGenStop,
    .pMHAL_AUDIO_SetDtsValue             = _MHAL_AUDIO_SetDtsValue,
    .pMHAL_AUDIO_SetDtsValues            = _MHAL_AUDIO_SetDtsValues,
    .pMHAL_AUDIO_Set_Debug_Level         = _MHAL_AUDIO_SetDebugLevel,
    .pMHAL_AUDIO_Resume                  = _MHAL_AUDIO_Resume,
    .pMHAL_AUDIO_Suspend                 = _MHAL_AUDIO_Suspend,
};

MHAL_AUDIO_AiDebugApi_t g_stMhalAudioAiDebugApi = {
    .pMHAL_AUDIO_Debug_Msg_Proc = _MHAL_AUDIO_DebugMsgProc,
};

MHAL_AUDIO_AoDebugApi_t g_stMhalAudioAoDebugApi = {
    .pMHAL_AUDIO_Debug_Msg_Proc = _MHAL_AUDIO_DebugMsgProc,
};

MHAL_AUDIO_InternalApi_t *MHAL_AUDIO_GetInternalApi(void)
{
    return &g_stMhalAudioInternalApi;
}

MHAL_AUDIO_AiDebugApi_t *MHAL_AUDIO_GetAiDebugApi(void)
{
    return &g_stMhalAudioAiDebugApi;
}

MHAL_AUDIO_AoDebugApi_t *MHAL_AUDIO_GetAoDebugApi(void)
{
    return &g_stMhalAudioAoDebugApi;
}
