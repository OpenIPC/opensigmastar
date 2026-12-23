#include "cam_os_wrapper.h"
#include "../../../hal/m6/mhve_ios.h"
#include "../inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_vcodec_common.h"
#include "../inc/drv_venc_clk.h"
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "cam_clkgen.h"
#include "voltage_ctrl.h"

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                    \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VENC_CLOCK_NUM 16

int venc_clock_venpll(unsigned int clk_rate);
int venc_clock_rate(venc_clk_type_e e_type, struct venc_device *dev, int rate);
int venc_clock_on(struct venc_device *dev, int on);
int venc_clock_init(venc_clk_type_e e_type, struct venc_device *dev, int clk_rate);
int venc_clock_deinit(struct venc_device *dev);
int venc_clock_check_valid(unsigned int clk, unsigned int clk_2nd);
int venc_get_resource_clk(venc_clk_type_e e_type, unsigned int *venc_clk, unsigned int *clk_speed);
int venc_set_source_clk(venc_clk_type_e e_type, struct venc_device *dev, unsigned int clk_rate);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

static void change_voltage(struct venc_device *dev, int on)
{
    if (dev->clk_rate > CODEC_CLKGEN_384MHZ || dev->clk_2ndpu_rate > CODEC_CLKGEN_384MHZ
        || dev->clk_axi_rate > CODEC_CLKGEN_384MHZ)
        set_core_voltage("core_power", VOLTAGE_DEMANDER_VENC, on ? VOLTAGE_CORE_1000 : VOLTAGE_CORE_900);
    else if (on)
        set_core_voltage("core_power", VOLTAGE_DEMANDER_VENC, VOLTAGE_CORE_900);
}

int venc_clock_venpll(unsigned int clk_rate)
{
    switch (clk_rate)
    {
        case CODEC_CLKGEN_300MHZ:
        case CODEC_CLKGEN_348MHZ:
        case CODEC_CLKGEN_420MHZ:
        case CODEC_CLKGEN_468MHZ:
        case CODEC_CLKGEN_504MHZ:
        case CODEC_CLKGEN_576MHZ:
            return 1;
        default:
            break;
    }

    return 0;
}

int venc_clock_rate(venc_clk_type_e e_type, struct venc_device *dev, int rate)
{
    int i = 0, best = 0, s32BestIdx = 0;
    struct clk *clock;
    struct clk *clk;
    struct clk_hw *clk_hw;
    struct clk_hw *parent;

    if (e_type == E_VENC_CLK_TYPE_2NDPU)
    {
        clock = dev->clocks[1];
    }
    else if (e_type == E_VENC_CLK_TYPE_AXI)
    {
        clock = dev->clocks[2];
    }
    else
    {
        clock = dev->clocks[0];
    }

    clk_hw = __CamClkGetHw(clock);
    if (clk_hw == NULL)
        return -1;

    for (i = 0;; i++)
    {
        int r;

        parent = CamClkGetParentByIndex(clk_hw, i);
        if (parent == NULL)
            break;
        clk = parent->clk;
        if (clk == NULL)
            break;
        r = CamClkGetRate(clk);

        if (vcodec_clock_special_source_disable(r))
            continue;

        VEN_DBG("clock source[%d] rate @%dhz\n", i, r);
        if (best < rate && best < r)
        {
            best = r;
            s32BestIdx = i + 1;
        }
        if (best > rate && r >= rate && r < best)
        {
            best = r;
            s32BestIdx = i + 1;
        }
    }

    if (e_type == E_VENC_CLK_TYPE_HW)
        dev->clk_idx = s32BestIdx;
    else if (e_type == E_VENC_CLK_TYPE_2NDPU)
        dev->clk_2ndpu_idx = s32BestIdx;
    else if (e_type == E_VENC_CLK_TYPE_AXI)
        dev->clk_axi_idx = s32BestIdx;

    VEN_DBG("rate selected @%dhz\n", best);

    return best;
}

int venc_clock_on(struct venc_device *dev, int on)
{
    int i;
    struct clk *clk;
    struct clk *parent;

    if (dev->clocks[0] == NULL)
    {
        VEN_ERR("invalid clk handle!\n");
        return -1;
    }

    if (!on)
    {
        if (!dev->clk_enabled)
            return 0;

        for (i = 0; i < VENC_CLOCK_NUM; i++)
        {
            clk = dev->clocks[i];
            if (clk == NULL)
                break;

            parent = CamClkGetParentByIndex(__CamClkGetHw(clk), 0)->clk;
            CamClkSetParent(clk, parent);
            CamClkDisableUnprepare(clk);
            VEN_DBG("disable clock[%d]\n", i);
        }
        dev->clk_enabled = 0;
    }
    else
    {
        if (dev->clk_enabled == 1)
            return 0;

        VEN_INFO("enable clock[0] @%d(hz)\n", dev->clk_rate);
        clk = dev->clocks[0];
        CamClkSetRate(clk, dev->clk_rate);
        CamClkPrepareEnable(clk);

        VEN_INFO("enable clock[1] @%d(hz)\n", dev->clk_2ndpu_rate);
        clk = dev->clocks[1];
        CamClkSetRate(clk, dev->clk_2ndpu_rate);
        CamClkPrepareEnable(clk);

        VEN_INFO("enable clock[2] @%d(hz)\n", dev->clk_axi_rate);
        clk = dev->clocks[2];
        CamClkSetRate(clk, dev->clk_axi_rate);
        CamClkPrepareEnable(clk);

        dev->clk_enabled = 1;
    }

    return 0;
}

int venc_clock_init(venc_clk_type_e e_type, struct venc_device *dev, int clk_rate)
{
    int i_venpll_index_in_clock_dtsi;
    struct clk *clock;
    struct clk_hw *parent;

    if (e_type == E_VENC_CLK_TYPE_HW)
    {
        clock = dev->clocks[0];
        if (clock == NULL)
            return -1;

        dev->clk_idx = 0;
        if (dev->venpll_support && venc_clock_venpll(clk_rate))
        {
            i_venpll_index_in_clock_dtsi = 0;
            parent = CamClkGetParentByIndex(__CamClkGetHw(clock), i_venpll_index_in_clock_dtsi);
            CamClkSetRate(parent->clk, CamClkRoundRate(parent->clk, clk_rate));
            clk_rate = CamClkGetRate(parent->clk);
        }

        clk_rate = venc_clock_rate(E_VENC_CLK_TYPE_HW, dev, clk_rate);
        CamClkSetRate(clock, clk_rate);
        dev->clk_rate = clk_rate;
        g_venc_clock = clk_rate;
    }
    else if (e_type == E_VENC_CLK_TYPE_2NDPU)
    {
        clock = dev->clocks[1];
        if (clock == NULL)
        {
            VEN_ERR("clock is null.\n");
            return -1;
        }

        dev->clk_2ndpu_idx = 0;
        if (dev->venpll_support && venc_clock_venpll(clk_rate))
        {
            struct clk_hw *parent;

            i_venpll_index_in_clock_dtsi = 3;
            parent = CamClkGetParentByIndex(__CamClkGetHw(clock), i_venpll_index_in_clock_dtsi);
            CamClkSetRate(parent->clk, CamClkRoundRate(parent->clk, clk_rate));
            clk_rate = CamClkGetRate(parent->clk);
        }

        clk_rate = venc_clock_rate(E_VENC_CLK_TYPE_2NDPU, dev, clk_rate);
        CamClkSetRate(clock, clk_rate);
        dev->clk_2ndpu_rate = clk_rate;
        g_venc_clock_2ndpu = clk_rate;
    }
    else if (e_type == E_VENC_CLK_TYPE_AXI)
    {
        clock = dev->clocks[2];
        if (clock == NULL)
        {
            VEN_ERR("clock is null.\n");
            return -1;
        }

        dev->clk_axi_idx = 0;
        if (dev->venpll_support && venc_clock_venpll(clk_rate))
        {
            struct clk_hw *parent;

            i_venpll_index_in_clock_dtsi = 3;
            parent = CamClkGetParentByIndex(__CamClkGetHw(clock), i_venpll_index_in_clock_dtsi);
            CamClkSetRate(parent->clk, CamClkRoundRate(parent->clk, clk_rate));
            clk_rate = CamClkGetRate(parent->clk);
        }

        clk_rate = venc_clock_rate(E_VENC_CLK_TYPE_AXI, dev, clk_rate);
        CamClkSetRate(clock, clk_rate);
        dev->clk_axi_rate = clk_rate;
        g_venc_clock_axi = clk_rate;
    }

    change_voltage(dev, 1);

    return 0;
}

int venc_clock_deinit(struct venc_device *dev)
{
    struct clk *clock = dev->clocks[0];

    if (clock == NULL)
        return -1;

    if (dev->clk_enabled)
        venc_clock_on(dev, 0);

    change_voltage(dev, 0);

    dev->clk_idx = -1;
    dev->clk_2ndpu_idx = -1;
    dev->clk_axi_idx = -1;

    return 0;
}

int venc_clock_check_valid(unsigned int clk, unsigned int clk_2nd)
{
    if (venc_clock_venpll(clk) && venc_clock_venpll(clk_2nd))
        return clk == clk_2nd;

    return 1;
}

int venc_get_resource_clk(venc_clk_type_e e_type, unsigned int *venc_clk, unsigned int *clk_speed)
{
    return 0;
}

int venc_set_source_clk(venc_clk_type_e e_type, struct venc_device *dev, unsigned int clk_rate)
{
    return 0;
}
