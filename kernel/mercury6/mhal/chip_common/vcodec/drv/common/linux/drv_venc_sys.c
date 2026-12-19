#include "../inc/drv_venc_sys.h"
#include "cam_os_wrapper.h"
#include "../../../hal/m6/mhve_ios.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_vcodec_common.h"
#include "../inc/drv_venc_clk.h"
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/proc_fs.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "mdrv_padmux.h"
#include "mdrv_puse.h"

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_ASSERT(cond, line, msg)                                                  \
    do                                                                               \
    {                                                                                \
        if (!(cond))                                                                 \
            VEN_ERR("[%s %d] assert !!:%s\n", __FUNCTION__, line, msg);              \
    } while (0)

#define HW_UART_0_REG_BASE 0xFD203C00
#define HW_UART_1_REG_BASE 0xFD207800

#define VEN_LOG_LEVEL_MAX 4

extern MhalCodecDev *g_sstar_v2_venc_dev;

static ssize_t ven_log_filter_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf);
static ssize_t ven_log_filter_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count);
static inline ssize_t venc_sys_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf, venc_clk_type_e e_type);
static inline ssize_t venc_sys_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count, venc_clk_type_e e_type);
static ssize_t ven_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t ven_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t ven_clock_2ndpu_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t ven_clock_2ndpu_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t ven_clock_axi_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t ven_clock_axi_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t venc_sys_fw_log_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf);
static ssize_t venc_sys_fw_log_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t venc_param_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t venc_param_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
void venc_sys_init(void *dev, const char *type);
void venc_sys_deinit(void *dev, const char *type);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

static unsigned char _user_count = 0;
static CamOsMutex_t _sys_mutex;

struct proc_dir_entry *venc_proc_dir = NULL;

static ssize_t ven_log_filter_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    int i;
    ssize_t ret = 0;

    for (i = 0; i < VEN_LOG_TAG_MAX_NUM; i++)
    {
        ssize_t byte_w = sprintf(buf, "%s:%d ", ven_log_filters[i].tag_str, ven_log_filters[i].log_level);
        ret += byte_w;
        buf += byte_w;
    }

    return ret;
}

static ssize_t ven_log_filter_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    char str[32];
    const char *buf_end = buf + count;
    uint8 wrong_format = 0;

    while (buf < buf_end)
    {
        if (*buf == ' ' || *buf == '\n')
        {
            buf++;
            continue;
        }

        if (sscanf(buf, "%s[ ]", str) != 1)
        {
            wrong_format = 1;
            break;
        }

        {
            char tag[9];
            int level;
            char *colon = strchr(str, ':');

            if (colon == NULL || colon == str || colon - str > 8)
            {
                wrong_format = 1;
                break;
            }

            memset(tag, 0, sizeof(tag));
            memcpy(tag, str, colon - str);
            if (sscanf(colon, ":%d", &level) != 1)
            {
                wrong_format = 1;
                break;
            }
            level = (level > VEN_LOG_LEVEL_MAX) ? VEN_LOG_LEVEL_MAX : level;
            level = (level < 0) ? 0 : level;

            if (strcmp("all", tag) == 0)
            {
                int i;

                for (i = 0; i < VEN_LOG_TAG_MAX_NUM; i++)
                    ven_log_filters[i].log_level = level;
            }
            else
            {
                int i;

                for (i = 0; i < VEN_LOG_TAG_MAX_NUM; i++)
                {
                    if (strcmp(ven_log_filters[i].tag_str, tag) == 0)
                    {
                        ven_log_filters[i].log_level = level;
                        break;
                    }
                }
                if (i == VEN_LOG_TAG_MAX_NUM)
                {
                    VEN_ERR("unknown tag --> %s\n", tag);
                    wrong_format = 1;
                    break;
                }
            }
        }

        buf += strlen(str);
    }

    if (wrong_format)
        VEN_ERR("illegal format\n");

    return count;
}

static inline ssize_t venc_sys_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf, venc_clk_type_e e_type)
{
    int i_clock_index_in_clock_dtsi = 0;
    int i_venpll_index_in_clock_dtsi;
    int rate;
    ssize_t ret = 0;
    venc_attribute *venc_attr = container_of(kobj_attr, venc_attribute, attr);
    struct venc_device *venc_dev = venc_attr->dev;
    struct clk *clock = venc_dev->clocks[e_type];
    struct clk *clk;
    struct clk_hw *clk_hw;
    ssize_t byte_w;
    int dev_clk_max, dev_clk_rate;

    clk_hw = __CamClkGetHw(clock);
    if (!venc_attr || !venc_dev || !clock || !clk_hw)
    {
        VEN_ERR("venc_attr=%p venc_dev=%p clock=%p clk_hw=%p.\n", venc_attr, venc_dev, clock, clk_hw);
        return 0;
    }

    CamOsTsemDown(&venc_dev->tGetBitsSem);

    if (e_type == E_VENC_CLK_TYPE_HW)
    {
        dev_clk_max = venc_dev->clk_max;
        dev_clk_rate = venc_dev->clk_rate ? venc_dev->clk_rate : g_venc_clock;
        i_venpll_index_in_clock_dtsi = 0;
    }
    else if (e_type == E_VENC_CLK_TYPE_2NDPU)
    {
        dev_clk_max = venc_dev->clk_2ndpu_max;
        dev_clk_rate = venc_dev->clk_2ndpu_rate ? venc_dev->clk_2ndpu_rate : g_venc_clock_2ndpu;
        i_venpll_index_in_clock_dtsi = 3;
    }
    else
    {
        dev_clk_max = venc_dev->clk_axi_max;
        dev_clk_rate = venc_dev->clk_axi_rate ? venc_dev->clk_axi_rate : g_venc_clock_axi;
        i_venpll_index_in_clock_dtsi = 3;
    }

    if (venc_dev->venpll_support)
    {
        struct clk_hw *parent = CamClkGetParentByIndex(clk_hw, i_venpll_index_in_clock_dtsi);
        int clk_max = 1024000000;
        int rounded_rate = 0;

        while (clk_max > 0)
        {
            char cur_mark[8] = {0};

            rate = CamClkRoundRate(parent->clk, clk_max);
            if (rate <= 1 || vcodec_clock_special_source_disable(rate))
                continue;

            if (rate != rounded_rate && rate <= dev_clk_max)
            {
                if (rate == dev_clk_rate)
                    strcpy(cur_mark, " <--");
                byte_w = sprintf(buf, " %d%s\n", rate, cur_mark);
                ret += byte_w;
                buf += byte_w;
            }

            rounded_rate = rate;
            clk_max -= 16000000;
        }
    }

    while (1)
    {
        char cur1_mark[8] = {0};
        struct clk_hw *parent;

        if (venc_dev->venpll_support && i_clock_index_in_clock_dtsi == i_venpll_index_in_clock_dtsi)
            i_clock_index_in_clock_dtsi++;

        parent = CamClkGetParentByIndex(clk_hw, i_clock_index_in_clock_dtsi++);
        if (parent == NULL)
            break;
        clk = parent->clk;
        if (clk == NULL)
            break;
        rate = CamClkGetRate(clk);
        if (rate > 1 && !vcodec_clock_special_source_disable(rate))
        {
            if (rate <= dev_clk_max)
            {
                if (rate == dev_clk_rate)
                    strcpy(cur1_mark, " <--");
                byte_w = sprintf(buf, " %d%s\n", rate, cur1_mark);
                ret += byte_w;
                buf += byte_w;
            }
        }
    }

    CamOsTsemUp(&venc_dev->tGetBitsSem);

    return ret;
}

static inline ssize_t venc_sys_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count, venc_clk_type_e e_type)
{
    venc_attribute *venc_attr = container_of(kobj_attr, venc_attribute, attr);
    struct venc_device *venc_dev = venc_attr->dev;
    long int rate;

    if (!kstrtol(buf, 10, &rate))
    {
        CamOsTsemDown(&venc_dev->tGetBitsSem);
        if (rate <= 0)
            rate = 1;
        else if (rate > venc_dev->clk_max)
            rate = venc_dev->clk_max;

        if (g_sstar_v2_venc_dev && g_sstar_v2_venc_dev->b_vpuInit)
        {
            CamOsTsemUp(&venc_dev->tGetBitsSem);
            VEN_ERR("venc dev created, no support set clk, pls set before createdev\n");
            return count;
        }

        venc_clock_init(e_type, venc_dev, rate);
        CamOsTsemUp(&venc_dev->tGetBitsSem);
    }

    return count;
}

static ssize_t ven_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    return venc_sys_clock_get(kobj, kobj_attr, buf, E_VENC_CLK_TYPE_HW);
}

static ssize_t ven_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    return venc_sys_clock_set(kobj, kobj_attr, buf, count, E_VENC_CLK_TYPE_HW);
}

static ssize_t ven_clock_2ndpu_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    return venc_sys_clock_get(kobj, kobj_attr, buf, E_VENC_CLK_TYPE_2NDPU);
}

static ssize_t ven_clock_2ndpu_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    return venc_sys_clock_set(kobj, kobj_attr, buf, count, E_VENC_CLK_TYPE_2NDPU);
}

static ssize_t ven_clock_axi_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    return venc_sys_clock_get(kobj, kobj_attr, buf, E_VENC_CLK_TYPE_AXI);
}

static ssize_t ven_clock_axi_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    return venc_sys_clock_set(kobj, kobj_attr, buf, count, E_VENC_CLK_TYPE_AXI);
}

static ssize_t venc_sys_fw_log_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    ssize_t byte_w;
    uint32 tmp;
    volatile unsigned short *p_uart_switch;

    tmp = CodecDevGetRegVirt(E_HW_UART0_REG_IDX);
    VEN_ASSERT(tmp == HW_UART_0_REG_BASE, 375, "neq HW_UART_0_REG_BASE");
    p_uart_switch = (volatile unsigned short *)(tmp + 0x150);

    tmp = CodecDevGetRegVirt(E_HW_UART1_REG_IDX);
    VEN_ASSERT(tmp == HW_UART_1_REG_BASE, 378, "neq HW_UART_1_REG_BASE");

    if (g_hw_uart_enable == 1 && (*p_uart_switch & 0xF) == 0x6)
        byte_w = sprintf(buf, "venc_fw uart is enabled.\n");
    else
        byte_w = sprintf(buf, "venc_fw uart is disabled.\n");

    return byte_w;
}

static ssize_t venc_sys_fw_log_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    int val = 0;
    uint32 tmp;
    volatile unsigned short *p_uart_switch;

    tmp = CodecDevGetRegVirt(E_HW_UART0_REG_IDX);
    VEN_ASSERT(tmp == HW_UART_0_REG_BASE, 401, "neq HW_UART_0_REG_BASE");
    p_uart_switch = (volatile unsigned short *)(tmp + 0x150);

    tmp = CodecDevGetRegVirt(E_HW_UART1_REG_IDX);
    VEN_ASSERT(tmp == HW_UART_1_REG_BASE, 405, "neq HW_UART_1_REG_BASE");

    if (buf == NULL)
    {
        VEN_ERR("invalid parameters, buf = %p\n", buf);
        return -1;
    }

    if (sscanf(buf, "%d", &val) == 1)
    {
        if (val)
        {
            if (mdrv_padmux_getpad(MDRV_PUSE_UART2_RX) != 4 || mdrv_padmux_getmode(MDRV_PUSE_UART2_RX) != 0x73
                || mdrv_padmux_getpad(MDRV_PUSE_UART2_TX) != 5 || mdrv_padmux_getmode(MDRV_PUSE_UART2_TX) != 0x73)
                VEN_WRN("pad mux not be enabled for uart2, please check padmux.dtsi OR try #riu_w 3f 56 0C temporarily\n");

            *p_uart_switch = (*p_uart_switch & 0xFFF0) | 0x6;

            g_hw_uart_enable = 1;
        }
        else
        {
            *p_uart_switch = *p_uart_switch & 0xFFF0;

            g_hw_uart_enable = 0;
        }
    }
    else
    {
        VEN_WRN("illegal enable/disable fw log format\n");
    }

    return count;
}

static ssize_t venc_param_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    MhalCodecDev *pDev = g_sstar_v2_venc_dev;
    MhalVencCtx *pCtx;
    EncOpenInfo *pstOpenPara;
    EncWaveParam *pWaveParam;
    int i;
    ssize_t byte_w, ret = 0;

    if (pDev)
    {
        byte_w = sprintf(buf, "\n/****dev param****/\n");
        ret += byte_w;
        buf += byte_w;

        byte_w = sprintf(buf, "minqpscaling_[formhe]_[formfe]\nminqpscaling_%d_%d\n", g_mheMinqpScaling, g_mfeMinqpScaling);
        ret += byte_w;
        buf += byte_w;

        byte_w = sprintf(buf, "\n/****per chn param****/\n");
        ret += byte_w;
        buf += byte_w;

        byte_w = sprintf(buf, "hvsqp_[chnId]_[enable/disable]_[level]\n");
        ret += byte_w;
        buf += byte_w;
        for (i = 0; i < 32; i++)
        {
            pCtx = (MhalVencCtx *)pDev->p_mctx[i];
            if (pCtx)
            {
                pstOpenPara = pCtx->pOpenInfo;
                pWaveParam = &pstOpenPara->EncStdParam.waveParam;
                byte_w = sprintf(buf, "hvsqp_%d_%d_%d\n", i, pWaveParam->hvsQPEnable, pWaveParam->hvsQpScale);
                ret += byte_w;
                buf += byte_w;
            }
        }

        byte_w = sprintf(buf, "\nmblv_[chnId]_[enable/disable]\n");
        ret += byte_w;
        buf += byte_w;
        for (i = 0; i < 32; i++)
        {
            pCtx = (MhalVencCtx *)pDev->p_mctx[i];
            if (pCtx)
            {
                pstOpenPara = pCtx->pOpenInfo;
                pWaveParam = &pstOpenPara->EncStdParam.waveParam;
                byte_w = sprintf(buf, "mblv_%d_%d\n", i,
                                 (pstOpenPara->bitstreamFormat == STD_HEVC) ? pWaveParam->cuLevelRCEnable
                                                                            : pWaveParam->mbLevelRcEnable);
                ret += byte_w;
                buf += byte_w;
            }
        }

        byte_w = sprintf(buf, "\n");
        ret += byte_w;
    }
    else
    {
        VEN_ERR("venc_param_get with NULL device\n");
    }

    return ret;
}

static ssize_t venc_param_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    MhalCodecDev *pDev = g_sstar_v2_venc_dev;
    MhalVencCtx *pCtx;
    EncOpenInfo *pstOpenPara;
    EncWaveParam *pWaveParam;
    char type[128] = {0};
    int param1 = 0, param2 = 0, param3 = 0;

    if (pDev)
    {
        if (sscanf(buf, "%s_", type) == 1)
        {
            if (strstr(type, "hvsqp"))
            {
                if (sscanf(buf + 6, "%d_%d_%d", &param1, &param2, &param3) != 3)
                    goto _param_err;
                pCtx = (MhalVencCtx *)pDev->p_mctx[param1];
                if (pCtx == NULL)
                    goto _param_err;

                pstOpenPara = pCtx->pOpenInfo;
                pWaveParam = &pstOpenPara->EncStdParam.waveParam;

                if (pWaveParam->hvsQPEnable != param2 || pWaveParam->hvsQpScale != param3)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x200;

                    pWaveParam->hvsQPEnable = param2;
                    pWaveParam->hvsQpScale = param3;
                }
            }
            else if (strstr(type, "mblv"))
            {
                if (sscanf(buf + 5, "%d_%d", &param1, &param2) != 2)
                    goto _param_err;
                pCtx = (MhalVencCtx *)pDev->p_mctx[param1];
                if (pCtx == NULL)
                    goto _param_err;

                pstOpenPara = pCtx->pOpenInfo;
                pWaveParam = &pstOpenPara->EncStdParam.waveParam;

                if (pstOpenPara->bitstreamFormat == STD_HEVC)
                {
                    if (pWaveParam->cuLevelRCEnable != param2)
                    {
                        if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                            pstOpenPara->enable_option |= 0x200;
                        pWaveParam->cuLevelRCEnable = param2;
                    }
                }
                else if (pstOpenPara->bitstreamFormat == STD_AVC)
                {
                    if (pWaveParam->cuLevelRCEnable != param2)
                    {
                        if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                            pstOpenPara->enable_option |= 0x200;
                        pWaveParam->mbLevelRcEnable = param2;
                    }
                }
            }
            else if (strstr(type, "minqpscaling"))
            {
                if (sscanf(buf + 13, "%d_%d", &param1, &param2) != 2)
                    goto _param_err;

                g_mheMinqpScaling = param1;
                g_mfeMinqpScaling = param2;
            }
        }

        return count;

_param_err:
        VEN_ERR("plz use check venc_param_get input format & valid chnId\n             your input argv:%s\n", buf);
    }
    else
    {
        VEN_ERR("venc_param_set with NULL device\n");
    }

    return count;
}

venc_attribute log_attr = {
    .attr = __ATTR(log_ctrl, 0600, ven_log_filter_get, ven_log_filter_set),
};
venc_attribute clk_attr = {
    .attr = __ATTR(ven_clock, 0600, ven_clock_get, ven_clock_set),
};
venc_attribute clk_2ndpu_attr = {
    .attr = __ATTR(ven_clock_2nd, 0600, ven_clock_2ndpu_get, ven_clock_2ndpu_set),
};

venc_attribute clk_axi_attr = {
    .attr = __ATTR(ven_clock_axi, 0600, ven_clock_axi_get, ven_clock_axi_set),
};

venc_attribute venc_fw_log_attr = {
    .attr = __ATTR(fw_log_ctrl, 0600, venc_sys_fw_log_get, venc_sys_fw_log_set),
};
venc_attribute venc_param_ctrl = {
    .attr = __ATTR(venc_param_ctrl, 0600, venc_param_get, venc_param_set),
};

static const struct attribute *venc_attrs[] = {
    &log_attr.attr.attr,
    &clk_attr.attr.attr,
    &clk_2ndpu_attr.attr.attr,
    &clk_axi_attr.attr.attr,
    &venc_fw_log_attr.attr.attr,
    &venc_param_ctrl.attr.attr,
    NULL,
};

struct kobject *venc_sys = NULL;
void venc_sys_init(void *dev, const char *type)
{
    CamOsMutexLock(&_sys_mutex);

    if (venc_sys == NULL)
        venc_sys = CamKobjectCreateAndAdd("venc", NULL);

    if (strcmp(type, "ven") == 0)
    {
        log_attr.dev = dev;
        clk_attr.dev = dev;
        clk_2ndpu_attr.dev = dev;

        clk_axi_attr.dev = dev;

        venc_fw_log_attr.dev = dev;
        venc_param_ctrl.dev = dev;
        if (venc_sys)
        {
            if (CamSysfsCreateFiles(venc_sys, venc_attrs))
                VEN_ERR("sysfs_create_files venc fail\n");
        }

        if (venc_proc_dir == NULL)
            venc_proc_dir = proc_mkdir("venc", NULL);
    }

    _user_count++;
    CamOsMutexUnlock(&_sys_mutex);
}

extern void ramlog_release_sysfs(void);

void venc_sys_deinit(void *dev, const char *type)
{
    CamOsMutexLock(&_sys_mutex);
    _user_count--;

    if (strcmp(type, "ven") == 0)
    {
        if (venc_sys)
        {
            CamSysfsRemoveFiles(venc_sys, venc_attrs);
            ramlog_release_sysfs();
        }

        if (venc_proc_dir)
        {
            remove_proc_entry("rc_records", venc_proc_dir);
            remove_proc_entry("reg_records", venc_proc_dir);
            remove_proc_entry("venc", NULL);
            venc_proc_dir = NULL;
        }
    }

    if (_user_count == 0 && venc_sys)
    {
        kobject_put(venc_sys);
        venc_sys = NULL;
    }

    CamOsMutexUnlock(&_sys_mutex);
}
