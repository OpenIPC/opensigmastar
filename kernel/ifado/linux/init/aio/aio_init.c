#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"
#include "aio_init.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "drv_clock.h"
#include "impl/aio/hal_common/mhal_audio.h"

#define AUDIO_NODE "sstar,audio"

MI_S32 _GetU32InfoFromDtsByType(InfoType_e eType, MI_U32 *pu32Value)
{
    struct device_node *pDevNode;
    const char *        pName       = NULL;
    MI_U32              au32Info[2] = {0};
    MI_S32              s32Ret;

    if (!pu32Value)
    {
        CamOsPrintf("[%s:%d] null pointer.pu32Value[%px].\n", __FUNCTION__, 54, pu32Value);
        return E_MI_ERR_NULL_PTR;
    }

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    if (!pDevNode)
    {
        CamOsPrintf("[%s:%d] null pointer.pDevNode[%px].\n", __FUNCTION__, 132, pDevNode);
        return -1;
    }

    switch (eType)
    {
        case E_INFO_TYPE_IRQ_NUM:
            *pu32Value = CamOfIrqToResource(pDevNode, 0, NULL);
            return MI_SUCCESS;

        case E_INFO_TYPE_HPF_ADC1_LEVEL:
            s32Ret = CamOfPropertyReadU32Array(pDevNode, "hpf-adc1-dmic2ch-level", au32Info, 2);
            if (s32Ret)
            {
                CamOsPrintf("[%s:%d] Failed to get %s from dts!\n", __FUNCTION__, 103, pName);
                return -1;
            }
            *pu32Value = au32Info[0] ? au32Info[1] : 0xFF;
            return MI_SUCCESS;

        case E_INFO_TYPE_I2S_RX0_TDM_BCK_INV:
            pName = "i2s-bck-inv";
            break;
        case E_INFO_TYPE_KEEP_ADC_POWER_ON:
            pName = "keep_adc_power_on";
            break;
        case E_INFO_TYPE_KEEP_DAC_POWER_ON:
            pName = "keep_dac_power_on";
            break;
        case E_INFO_TYPE_DMIC_BCK_MODE:
            pName = "dmic-bck-mode";
            break;

        case E_INFO_TYPE_I2S_RX0_TDM_WS_PGM:
        case E_INFO_TYPE_I2S_RX0_TDM_WS_WIDTH:
        case E_INFO_TYPE_I2S_RX0_TDM_WS_INV:
        case E_INFO_TYPE_I2S_TX0_TDM_WS_PGM:
        case E_INFO_TYPE_I2S_TX0_TDM_WS_WIDTH:
        case E_INFO_TYPE_I2S_TX0_TDM_WS_INV:
        case E_INFO_TYPE_I2S_TX0_TDM_BCK_INV:
        case E_INFO_TYPE_I2S_TX0_TDM_ACTIVE_SLOT:
        case E_INFO_TYPE_DMIC_BCK_EXT_MODE:
        case E_INFO_TYPE_I2S_RX_MODE:
        case E_INFO_TYPE_I2S_RX_SHORT_FF_MODE:
        case E_INFO_TYPE_I2S_TX_SHORT_FF_MODE:
        case E_INFO_TYPE_AMP_GPIO:
        case E_INFO_TYPE_I2S_RX0_TDM_CH_SWAP:
        case E_INFO_TYPE_I2S_TX0_TDM_CH_SWAP:
        case E_INFO_TYPE_HPF_ADC2_LEVEL:
        case E_INFO_TYPE_HPF_DMIC_LEVEL:
        case E_INFO_TYPE_ADC_OUT_SEL:
            break;

        default:
            CamOsPrintf("[%s:%d] Unknown info type %d!\n", __FUNCTION__, 123, eType);
            return -1;
    }

    s32Ret = CamofPropertyReadU32(pDevNode, pName, au32Info);
    if (s32Ret)
    {
        CamOsPrintf("[%s:%d] Failed to get %s from dts!\n", __FUNCTION__, 116, pName);
        return -1;
    }
    *pu32Value = au32Info[0];
    return MI_SUCCESS;
}

MI_S32 _GetArrayInfoFromDtsByType(InfoType_e eType, MI_U32 *pau32Array, MI_U32 u32ArrayItems)
{
    struct device_node *pDevNode;
    const char *        pName;

    if (!pau32Array || !u32ArrayItems)
    {
        CamOsPrintf("[%s:%d] null pointer or array size is 0. pau32Array[%px] u32ArrayItems[%d]\n", __FUNCTION__, 148,
                    pau32Array, u32ArrayItems);
        return -1;
    }

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    if (!pDevNode)
    {
        CamOsPrintf("[%s:%d] null pointer.pDevNode[%px].\n", __FUNCTION__, 219, pDevNode);
        return -1;
    }

    switch (eType)
    {
        case E_INFO_TYPE_AMP_GPIO:
            pName = "amp-pad";
            break;
        case E_INFO_TYPE_I2S_RX0_TDM_CH_SWAP:
            pName = "i2s-rx0-tdm-ch-swap";
            break;
        case E_INFO_TYPE_I2S_TX0_TDM_CH_SWAP:
            pName = "i2s-tx0-tdm-ch-swap";
            break;
        case E_INFO_TYPE_HPF_ADC1_LEVEL:
            pName = "hpf-adc1-dmic2ch-level";
            break;
        case E_INFO_TYPE_HPF_ADC2_LEVEL:
            pName = "hpf-adc2-level";
            break;
        case E_INFO_TYPE_HPF_DMIC_LEVEL:
            pName = "hpf-dmic4ch-level";
            break;
        case E_INFO_TYPE_DMIC_BCK_MODE:
            pName = "dmic-bck-mode";
            break;
        case E_INFO_TYPE_ADC_OUT_SEL:
            pName = "adc-out-sel";
            break;
        default:
            return -1;
    }

    if (CamOfPropertyReadU32Array(pDevNode, pName, pau32Array, u32ArrayItems))
    {
        CamOsPrintf("[%s:%d] Failed to get %s from dts.\n", __FUNCTION__, 212, pName);
        return -1;
    }
    return MI_SUCCESS;
}

int _EnableClk(void)
{
    struct device_node *pDevNode;
    void *              pClk48M;
    void *              pClk384M;
    int                 ret = 0;

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    if (!pDevNode)
    {
        CamOsPrintf("[%s:%d] null pointer.pDevNode[%px].\n", __FUNCTION__, 242, pDevNode);
        return E_MI_ERR_NULL_PTR;
    }

    pClk48M  = sstar_clk_get(pDevNode, 0);
    pClk384M = sstar_clk_get(pDevNode, 1);
    if (!pClk48M)
    {
        CamOsPrintf("Get audio 48M clock fail!\n");
        return E_MI_ERR_NULL_PTR;
    }
    if (!pClk384M)
    {
        CamOsPrintf("Get audio 384M clock fail!\n");
        return E_MI_ERR_NULL_PTR;
    }

    if (!sstar_clk_is_enabled(pClk48M))
    {
        ret = sstar_clk_prepare_enable(pClk48M);
    }
    if (!sstar_clk_is_enabled(pClk384M))
    {
        ret = sstar_clk_prepare_enable(pClk384M);
    }
    return ret;
}

int _InitAudPll(void)
{
    struct device_node *pDevNode;
    struct clk *        pClk;

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    pClk     = of_clk_get(pDevNode, 2);
    if (!pClk)
    {
        CamOsPrintf("[AUDIO HAL] Get audio clock fail!\n");
        return -1;
    }

    if (!CamClkIsEnable(pClk))
    {
        CamClkPrepare(pClk);
        CamClkEnable(pClk);
        CamClkSetRate(pClk, 48000000);
    }
    else
    {
        CamClkSetRate(pClk, 48000000);
    }
    return 0;
}

int _InitClk432Pll(void)
{
    struct device_node *pDevNode;
    struct clk *        pClk;

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    pClk     = of_clk_get(pDevNode, 1);
    if (!pClk)
    {
        CamOsPrintf("[AUDIO HAL] Get audio clock fail!\n");
        return -1;
    }

    if (!CamClkIsEnable(pClk))
    {
        CamClkPrepare(pClk);
        CamClkEnable(pClk);
    }
    return 0;
}

int _DeinitAudMain(void)
{
    struct device_node *pDevNode;
    struct clk *        pBachClk;
    struct clk *        pClk432;

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    pBachClk = of_clk_get(pDevNode, 0);
    pClk432  = of_clk_get(pDevNode, 1);
    if (!pBachClk)
    {
        CamOsPrintf("[AUDIO HAL] Get BachpLL CLK fail!\n");
        return -1;
    }
    if (!pClk432)
    {
        CamOsPrintf("[AUDIO HAL] Get 432clock fail!\n");
        return -1;
    }

    if (sstar_clk_is_enabled(pBachClk))
    {
        sstar_clk_disable_unprepare(pBachClk);
    }
    if (sstar_clk_is_enabled(pClk432))
    {
        sstar_clk_disable_unprepare(pClk432);
    }
    return 0;
}

int _SetBachPLLandMclkFreq(unsigned long nRate)
{
    struct device_node *pDevNode;
    struct clk *        pClk;
    struct clk_hw *     pParent;

    pDevNode = of_find_compatible_node(NULL, NULL, AUDIO_NODE);
    pClk     = of_clk_get(pDevNode, 0);
    if (!pClk)
    {
        CamOsPrintf("[AUDIO HAL] Get audio clock fail!\n");
        goto fail;
    }

    if (!CamClkIsEnable(pClk))
    {
        pParent = CamClkGetParentByIndex(__CamClkGetHw(pClk), 3);
        CamClkSetParent(pClk, pParent->clk);
        CamClkPrepare(pClk);
        CamClkEnable(pClk);
    }
    if (CamClkSetRate(pClk, nRate))
    {
        goto fail;
    }
    return 0;

fail:
    CamOsPrintf("[AUDIO HAL] BACH PLL Open Fail!\n");
    return -1;
}

static int mi_aio_insmod(void)
{
    CamOsPrintf("module [%s] init\n", "aio");
    MHAL_AUDIO_Module_Init();
    return 0;
}

static void mi_aio_rmmod(void)
{
    CamOsPrintf("module [%s] deinit\n", "aio");
    MHAL_AUDIO_Module_DeInit();
}

MI_MODULE_DEFINE(aio, mi_aio_insmod, mi_aio_rmmod);
