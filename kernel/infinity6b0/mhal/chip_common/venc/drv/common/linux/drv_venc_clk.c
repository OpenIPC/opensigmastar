#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../../hal/i6b0/mhve_ios.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_venc_clk.h"
#include "../inc/drv_venc_sys.h"
#include "../inc/drv_codec_module.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/i6b0/fwVPU_if.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../sstar_v2/inc/drv_venc_wrapper.h"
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

inline int venc_clock_venpll(unsigned int clk_rate);
int venc_clock_rate(venc_clk_type_e e_type, struct venc_device *dev, int rate);
int venc_clock_on(struct venc_device *dev, int on);
int venc_clock_init(venc_clk_type_e e_type, struct venc_device *dev, int clk_rate);
int venc_clock_deinit(struct venc_device *dev);
int venc_clock_check_valid(unsigned int clk, unsigned int clk_2nd);
int venc_get_resource_clk(venc_clk_type_e e_type, unsigned int *venc_clk, unsigned int *clk_speed);
int venc_set_source_clk(venc_clk_type_e e_type, struct venc_device *dev, unsigned int clk_rate);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

inline int venc_clock_venpll(unsigned int clk_rate)
{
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
    void *pvVar1;
    u32 uVar2;
    int a2;
    struct clk *pcVar3;
    void *p0;
    u32 *puVar4;
    int iVar5;

    pcVar3 = dev->clocks[0];
    if (pcVar3 == NULL)
    {
        if (-1 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-e][%s] invalid clk handle!\n",ven_log_filters[2].tag_str);
        }
        return -1;
    }
    if (on != 0)
    {
        if (2 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-i][%s] enable clock[0] @%d(hz)\n",ven_log_filters[2].tag_str,dev->clk_rate);
        }
        CamClkSetRate(pcVar3,dev->clk_rate);
        uVar2 = CamClkPrepare(pcVar3);
        if ((uVar2 == 0) && (uVar2 = CamClkEnable(pcVar3), uVar2 != 0))
        {
            CamClkUnprepare(pcVar3);
        }
        pcVar3 = dev->clocks[1];
        if (2 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-i][%s] enable clock[1] @%d(hz)\n",ven_log_filters[2].tag_str, dev->clk_2ndpu_rate);
        }
        CamClkSetRate(pcVar3,dev->clk_2ndpu_rate);
        uVar2 = CamClkPrepare(pcVar3);
        if ((uVar2 == 0) && (uVar2 = CamClkEnable(pcVar3), uVar2 != 0))
        {
            CamClkUnprepare(pcVar3);
        }
        dev->clk_enabled = 1;
        return 0;
    }
    puVar4 = &(dev->char_dev).count;
    a2 = 0;
    do
    {
        puVar4 = puVar4 + 1;
        p0 = (void *)*puVar4;
        iVar5 = a2 + 1;
        if (p0 == NULL) break;
        pvVar1 = __CamClkGetHw(p0);
        pvVar1 = CamClkGetParentByIndex(pvVar1,0);
        CamClkSetParent(p0,*(void **)((int)pvVar1 + 4));
        CamClkDisable(p0);
        CamClkUnprepare(p0);
        if (3 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-d][%s] disable clock[%d]\n",ven_log_filters[2].tag_str,a2);
        }
        a2 = iVar5;
    } while (iVar5 != 0x10);
    dev->clk_enabled = 0;
    return 0;
}

int venc_clock_init(venc_clk_type_e e_type, struct venc_device *dev, int clk_rate)
{
    u32 p1;
    u32 *puVar1;
    struct clk *pcVar2;

    if (e_type == E_VENC_CLK_TYPE_HW)
    {
        pcVar2 = dev->clocks[0];
        if (pcVar2 == NULL)
        {
            return -1;
        }
        dev->clk_idx = 0;
        p1 = venc_clock_rate(E_VENC_CLK_TYPE_HW,dev,clk_rate);
        CamClkSetRate(pcVar2,p1);
        dev->clk_rate = p1;
        puVar1 = &g_venc_clock;
    }
    else
    {
        if (e_type != E_VENC_CLK_TYPE_2NDPU)
        {
            return 0;
        }
        pcVar2 = dev->clocks[1];
        if (pcVar2 == NULL)
        {
            if (ven_log_filters[2].log_level < 0)
            {
                return -1;
            }
            CamOsPrintf("[ven-e][%s] clock is null.\n",ven_log_filters[2].tag_str);
            return -1;
        }
        dev->clk_2ndpu_idx = 0;
        p1 = venc_clock_rate(E_VENC_CLK_TYPE_2NDPU,dev,clk_rate);
        CamClkSetRate(pcVar2,p1);
        puVar1 = &g_venc_clock_2ndpu;
        dev->clk_2ndpu_rate = p1;
    }
    *puVar1 = p1;
    return 0;
}

int venc_clock_deinit(struct venc_device *dev)
{
    if (dev->clocks[0] != NULL)
    {
        if (dev->clk_enabled != 0)
        {
            venc_clock_on(dev,0);
        }
        dev->clk_idx = -1;
        dev->clk_2ndpu_idx = -1;
        return 0;
    }
    return -1;
}

int venc_clock_check_valid(unsigned int clk, unsigned int clk_2nd)
{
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
