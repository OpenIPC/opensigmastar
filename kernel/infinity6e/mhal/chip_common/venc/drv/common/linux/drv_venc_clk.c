#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "../inc/drv_codec_module.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../../hal/i6e/fwVPU_if.h"
#include "../inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../../hal/i6e/mhve_ios.h"
#include "../../sstar_v2/inc/drv_venc_wrapper.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_venc_clk.h"
#include "cam_clkgen.h"

void set_core_voltage(int demander, int mV);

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

void change_voltage(struct venc_device *dev, int on)
{
    if (dev->clk_rate > 384000000 || dev->clk_2ndpu_rate > 320000000)
        set_core_voltage(2, on ? 1000 : 900);
    else if (on)
        set_core_voltage(2, 900);
}

int venc_clock_venpll(unsigned int clk_rate)
{
    if (clk_rate + 0xee1e5d00 < 0x2dc6c01)
    {
        return (u32)(clk_rate != 320000000);
    }
    return 0;
}

int venc_clock_rate(venc_clk_type_e e_type, struct venc_device *dev, int rate)
{
    struct clk *p0;
    void *p0_00;
    void *pvVar1;
    struct venc_device *pvVar2;
    struct venc_device *pvVar3;
    u32 p1;
    struct venc_device *pvVar5;

    p0 = dev->clocks[0];
    if (e_type == E_VENC_CLK_TYPE_2NDPU)
        p0 = dev->clocks[1];
    pvVar5 = dev;
    p0_00 = __CamClkGetHw(p0);
    if (p0_00 == NULL)
    {
        pvVar3 = (struct venc_device *)0xffffffff;
    }
    else
    {
        p1 = 0;
        pvVar3 = NULL;
        while ((pvVar1 = CamClkGetParentByIndex(p0_00,p1), pvVar1 != NULL && (*(void **)((int)pvVar1 + 4) != NULL)))
        {
            pvVar2 = (struct venc_device *)CamClkGetRate(*(void **)((int)pvVar1 + 4));
            if (3 < ven_log_filters[2].log_level)
            {
                CamOsPrintf("[ven-d][%s] clock source[%d] rate @%dhz\n", ven_log_filters[2].tag_str, p1, pvVar2);
                pvVar5 = pvVar2;
            }
            if (((int)pvVar3 < rate) && ((int)pvVar3 < (int)pvVar2))
                pvVar3 = pvVar2;
            if (((rate < (int)pvVar3) && (rate <= (int)pvVar2)) && ((int)pvVar2 <= (int)pvVar3))
                pvVar3 = pvVar2;
            p1 = p1 + 1;
        }
        if (e_type == E_VENC_CLK_TYPE_HW)
        {
            dev->clk_idx = p1;
        }
        else if (e_type == E_VENC_CLK_TYPE_2NDPU)
            dev->clk_2ndpu_idx = p1;
        if (3 < ven_log_filters[2].log_level)
            CamOsPrintf("[ven-d][%s] rate selected @%dhz\n", ven_log_filters[2].tag_str, pvVar3);
    }
    return (int)pvVar3;
}

int venc_clock_on(struct venc_device *dev, int on)
{
    int iVar1;
    int iVar3;
    int iVar4;
    struct clk *pcVar5;
    struct clk **ppcVar6;

    pcVar5 = dev->clocks[0];
    if (pcVar5 == NULL)
    {
        if (-1 < ven_log_filters[2].log_level)
            CamOsPrintf("[ven-e][%s] invalid clk handle!\n", ven_log_filters[2].tag_str);
        iVar1 = -1;
    }
    else if (on == 0)
    {
        iVar1 = 0;
        ppcVar6 = dev->clocks;
        do
        {
            pcVar5 = *ppcVar6;
            iVar4 = iVar1 + 1;
            if (pcVar5 == NULL)
                break;
            iVar3 = CamClkGetParentByIndex(__CamClkGetHw(pcVar5),0);
            CamClkSetParent(pcVar5,*(u32 *)(iVar3 + 4));
            CamClkDisable(pcVar5);
            CamClkUnprepare(pcVar5);
            if (3 < ven_log_filters[2].log_level)
                CamOsPrintf("[ven-d][%s] disable clock[%d]\n", ven_log_filters[2].tag_str, iVar1);
            iVar1 = iVar4;
            ppcVar6 = ppcVar6 + 1;
        } while (iVar4 != 0x10);
        iVar1 = 0;
        dev->clk_enabled = 0;
    }
    else
    {
        if (2 < ven_log_filters[2].log_level)
            CamOsPrintf("[ven-i][%s] enable clock[0] @%d(hz)\n", ven_log_filters[2].tag_str, dev->clk_rate);
        CamClkSetRate(pcVar5,dev->clk_rate);
        iVar1 = CamClkPrepare(pcVar5);
        if ((iVar1 == 0) && (iVar1 = CamClkEnable(pcVar5), iVar1 != 0))
            CamClkUnprepare(pcVar5);
        pcVar5 = dev->clocks[1];
        if (2 < ven_log_filters[2].log_level)
            CamOsPrintf("[ven-i][%s] enable clock[1] @%d(hz)\n", ven_log_filters[2].tag_str, dev->clk_2ndpu_rate);
        CamClkSetRate(pcVar5,dev->clk_2ndpu_rate);
        iVar1 = CamClkPrepare(pcVar5);
        if ((iVar1 == 0) && (iVar1 = CamClkEnable(pcVar5), iVar1 != 0))
            CamClkUnprepare(pcVar5);
        iVar1 = 0;
        dev->clk_enabled = 1;
    }
    return iVar1;
}

int venc_clock_init(venc_clk_type_e e_type, struct venc_device *dev, int clk_rate)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 *puVar4;
    struct clk *pcVar5;

    if (e_type == E_VENC_CLK_TYPE_HW)
    {
        pcVar5 = dev->clocks[0];
        if (pcVar5 == NULL)
            return -1;
        dev->clk_idx = 0;
        if ((dev->venpll_support != 0) && (iVar1 = venc_clock_venpll(clk_rate), iVar1 != 0))
        {
            uVar2 = __CamClkGetHw(pcVar5);
            iVar1 = CamClkGetParentByIndex(uVar2,0);
            uVar2 = CamClkRoundRate(*(u32 *)(iVar1 + 4),clk_rate);
            CamClkSetRate(*(u32 *)(iVar1 + 4),uVar2);
            clk_rate = CamClkGetRate(*(u32 *)(iVar1 + 4));
        }
        uVar3 = venc_clock_rate(E_VENC_CLK_TYPE_HW,dev,clk_rate);
        CamClkSetRate(pcVar5,uVar3);
        puVar4 = &g_venc_clock;
        dev->clk_rate = uVar3;
    }
    else
    {
        if (e_type != E_VENC_CLK_TYPE_2NDPU)
        {
            change_voltage(dev,1);
            return 0;
        }
        pcVar5 = dev->clocks[1];
        if (pcVar5 == NULL)
        {
            if (ven_log_filters[2].log_level >= 0)
            {
                CamOsPrintf("[ven-e][%s] clock is null.\n", ven_log_filters[2].tag_str);
                return -1;
            }
            return -1;
        }
        dev->clk_2ndpu_idx = 0;
        if ((dev->venpll_support != 0) && (iVar1 = venc_clock_venpll(clk_rate), iVar1 != 0))
        {
            uVar2 = __CamClkGetHw(pcVar5);
            iVar1 = CamClkGetParentByIndex(uVar2,3);
            uVar2 = CamClkRoundRate(*(u32 *)(iVar1 + 4),clk_rate);
            CamClkSetRate(*(u32 *)(iVar1 + 4),uVar2);
            clk_rate = CamClkGetRate(*(u32 *)(iVar1 + 4));
        }
        uVar3 = venc_clock_rate(E_VENC_CLK_TYPE_2NDPU,dev,clk_rate);
        CamClkSetRate(pcVar5,uVar3);
        puVar4 = &g_venc_clock_2ndpu;
        dev->clk_2ndpu_rate = uVar3;
    }
    *puVar4 = uVar3;
    change_voltage(dev,1);
    return 0;
}

int venc_clock_deinit(struct venc_device *dev)
{
    if (dev->clocks[0] != NULL)
    {
        if (dev->clk_enabled != 0)
            venc_clock_on(dev,0);
        dev->clk_idx = -1;
        dev->clk_2ndpu_idx = -1;
        change_voltage(dev,0);
        return 0;
    }
    return -1;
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
