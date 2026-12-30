#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/proc_fs.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "../inc/drv_venc_sys.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/fwVPU_if.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../../hal/i6b0/mhve_ios.h"
#include "../../sstar_v2/inc/drv_venc_wrapper.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_venc_clk.h"
#include "../inc/drv_codec_module.h"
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

static ssize_t ven_log_filter_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf);
static ssize_t ven_log_filter_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count);
static ssize_t venc_sys_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf, venc_clk_type_e e_type);
static ssize_t venc_sys_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count, venc_clk_type_e e_type);
static ssize_t ven_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t ven_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t ven_clock_2ndpu_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t ven_clock_2ndpu_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t venc_sys_fw_log_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf);
static inline ssize_t venc_sys_fw_log_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t venc_param_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t venc_param_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static int venc_rc_records_show(struct seq_file *m, void *v);
static int venc_reg_records_show(struct seq_file *m, void *v);
static int venc_rc_records_open(struct inode *inode, struct file *file);
static int venc_reg_records_open(struct inode *inode, struct file *file);
void venc_sys_init(void *dev, const char *type);
void venc_sys_deinit(void *dev, const char *type);
void venc_sys_add_rc_record(void *handle, venc_rc_record *record);
void venc_sys_add_reg_record(unsigned int reg_addr, short unsigned int value, unsigned char write);

extern int ven_reg_log_on;
extern struct MhalVencDev_t *g_sstar_v2_venc_dev;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

venc_rc_record rc_records[2048];

venc_reg_record reg_records[500];

static int rc_record_pos_w;

static int rc_record_pos_r;

static int rc_record_num;

static int reg_record_pos_w;

static int reg_record_pos_r;

static int reg_record_num;

static unsigned char _user_count;
static CamOsMutex_t _sys_mutex;

struct proc_dir_entry *venc_proc_dir;

static ssize_t ven_log_filter_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    ssize_t ret = 0;
    int len;
    int i;

    for (i = 0; i < VEN_LOG_TAG_MAX_NUM; i++)
    {
        len = sprintf(buf, "%s:%d ", ven_log_filters[i].tag_str, ven_log_filters[i].log_level);
        ret += len;
        buf += len;
    }
    ret += sprintf(buf, "reg:%d\n", ven_reg_log_on > 0);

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
            if (strcmp("reg", tag) == 0)
            {
                ven_reg_log_on = level;
            }
            else if (strcmp("all", tag) == 0)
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

static ssize_t venc_sys_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf, venc_clk_type_e e_type)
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
        dev_clk_max = 0;
        dev_clk_rate = 0;
        i_venpll_index_in_clock_dtsi = 0;
    }

    if (venc_dev->venpll_support)
    {
        struct clk_hw *parent = CamClkGetParentByIndex(clk_hw, i_venpll_index_in_clock_dtsi);
        int clk_max = 1024000000;
        int rounded_rate = 0;

        while (clk_max)
        {
            char cur_mark[8] = {0};

            rate = CamClkRoundRate(parent->clk, clk_max);
            if (rate <= 1)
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
        if (rate > 1)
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

static ssize_t venc_sys_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count, venc_clk_type_e e_type)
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

static ssize_t venc_sys_fw_log_get(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    if (((g_hw_uart_enable == 1) && ((*(volatile u16 *)0xFD203C0C) == 0x100)) && ((*(volatile u16 *)0xFD20794C) == 0x10))
    {
        strcpy(buf,"venc_fw uart is enabled.\n");
        return 0x19;
    }
    strcpy(buf,"venc_fw uart is disabled.\n");
    return 0x1a;
}

static inline ssize_t venc_sys_fw_log_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    int iVar1;
    u32 local_14;

    local_14 = 0;
    if (buf == NULL)
    {
        if (-1 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-e][%s] invalid parameters, buf = %p\n",ven_log_filters[2].tag_str, NULL);
        }
        count = 0xffffffff;
    }
    else
    {
        iVar1 = sscanf(buf,"%d",&local_14);
        if (iVar1 == 1)
        {
            if (local_14 == 0)
            {
                (*(volatile u16 *)0xFD203C0C) = (*(volatile u16 *)0xFD203C0C) & 0xfeff;
                (*(volatile u16 *)0xFD20794C) = (*(volatile u16 *)0xFD20794C) & 0xffef;
                g_hw_uart_enable = local_14;
            }
            else
            {
                (*(volatile u16 *)0xFD203C0C) = 0x100;
                (*(volatile u16 *)0xFD20794C) = 0x10;
                g_hw_uart_enable = 1;
            }
        }
        else if (0 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-w][%s] illegal enable/disable fw log format\n",ven_log_filters[2].tag_str);
        }
    }
    return count;
}

static ssize_t venc_param_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    MhalVencDev *pDev = g_sstar_v2_venc_dev;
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
        for (i = 0; i < ARRAY_SIZE(pDev->p_mctx); i++)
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
        for (i = 0; i < ARRAY_SIZE(pDev->p_mctx); i++)
        {
            pCtx = (MhalVencCtx *)pDev->p_mctx[i];
            if (pCtx)
            {
                pstOpenPara = pCtx->pOpenInfo;
                pWaveParam = &pstOpenPara->EncStdParam.waveParam;
                byte_w = sprintf(buf, "mblv_%d_%d\n", i, (pstOpenPara->bitstreamFormat == STD_HEVC) ? pWaveParam->cuLevelRCEnable : pWaveParam->mbLevelRcEnable);
                ret += byte_w;
                buf += byte_w;
            }
        }
        byte_w = sprintf(buf, "\n");
        ret += byte_w;
    }
    else
        VEN_ERR("venc_param_get with NULL device\n");
    return ret;
}

static ssize_t venc_param_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    MhalVencDev *pDev = g_sstar_v2_venc_dev;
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

static int venc_rc_records_show(struct seq_file *m, void *v)
{
    u32 uVar1;
    char *a3;
    int iVar2;

    seq_printf(m, "num,type,actual qp,target qp,actual bits,target bits,sse,intra count,inter count,merge count,skip count\n" );
    iVar2 = 0;
    while (iVar2 < rc_record_num)
    {
        uVar1 = rc_record_pos_r + iVar2 & 0x800007ff;
        iVar2 = iVar2 + 1;
        if ((int)uVar1 < 0)
        {
            uVar1 = ~(~((uVar1 - 1) * 0x200000) >> 0x15) + 1;
        }
        a3 = "I";
        if (rc_records[uVar1].type != 0)
        {
            a3 = "P";
        }
        seq_printf(m,"%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",rc_records[uVar1].frm_idx,a3, (u32)rc_records[uVar1].actual_qp,(u32)rc_records[uVar1].enc_qp, rc_records[uVar1].actual_bits,rc_records[uVar1].target_bits, (u32)rc_records[uVar1].sse_y,rc_records[uVar1].intra_cnt,rc_records[uVar1].inter_cnt ,rc_records[uVar1].merge_cnt,rc_records[uVar1].skip_cnt);
    }
    return 0;
}

static int venc_reg_records_show(struct seq_file *m, void *v)
{
    int iVar1;
    char *pcVar2;
    int iVar3;

    for (iVar3 = 0; iVar3 < reg_record_num; iVar3 = iVar3 + 1)
    {
        iVar1 = (((((u64)((reg_record_pos_r + iVar3) % (500)) << 32) | ((reg_record_pos_r + iVar3) / (500)))) >> 0x20);
        pcVar2 = "mem16 0x%06x 1\\\\0x%04x\n";
        if (reg_records[iVar1].write != 0)
            pcVar2 = "w2 0x%06x 0x%04x\n";
        seq_printf(m,pcVar2,reg_records[iVar1].reg_addr,reg_records[iVar1].value);
    }
    return 0;
}

static int venc_rc_records_open(struct inode *inode, struct file *file)
{
    u32 uVar1;

    uVar1 = single_open(file,venc_rc_records_show,NULL);
    return uVar1;
}

static int venc_reg_records_open(struct inode *inode, struct file *file)
{
    u32 uVar1;

    uVar1 = single_open(file,venc_reg_records_show,NULL);
    return uVar1;
}

venc_attribute log_attr = {NULL, {{"log_ctrl", 384}, ven_log_filter_get, ven_log_filter_set}};
venc_attribute clk_attr = {NULL, {{"ven_clock", 384}, ven_clock_get, ven_clock_set}};
venc_attribute clk_2ndpu_attr = {NULL, {{"ven_clock_2nd", 384}, ven_clock_2ndpu_get, ven_clock_2ndpu_set}};

venc_attribute venc_fw_log_attr = {NULL, {{"fw_log_ctrl", 384}, venc_sys_fw_log_get, venc_sys_fw_log_set}};
venc_attribute venc_param_ctrl = {NULL, {{"venc_param_ctrl", 384}, venc_param_get, venc_param_set}};

static const struct attribute *venc_attrs[6] = {
    (void *)((char *)&log_attr + 4), (void *)((char *)&clk_attr + 4), (void *)((char *)&clk_2ndpu_attr + 4),
    (void *)((char *)&venc_fw_log_attr + 4), (void *)((char *)&venc_param_ctrl + 4),
};

static const struct file_operations venc_rc_records_ops = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, venc_rc_records_open, NULL, single_release};

static const struct file_operations venc_reg_records_ops = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, venc_reg_records_open, NULL, single_release};

struct kobject *venc_sys;
void venc_sys_init(void *dev, const char *type)
{
    CamOsMutexLock(&_sys_mutex);
    if (venc_sys == NULL)
        venc_sys = CamKobjectCreateAndAdd("venc",NULL);
    if (strcmp(type,"ven") == 0)
    {
        log_attr.dev = dev;
        clk_attr.dev = dev;
        clk_2ndpu_attr.dev = dev;
        venc_fw_log_attr.dev = dev;
        venc_param_ctrl.dev = dev;
        if (((venc_sys != NULL) && CamSysfsCreateFiles(venc_sys,venc_attrs) != 0) && (-1 < ven_log_filters[2].log_level))
            CamOsPrintf("[ven-e][%s] sysfs_create_files venc fail\n", ven_log_filters[2].tag_str);
        if (venc_proc_dir == NULL)
        {
            venc_proc_dir = proc_mkdir("venc",NULL);
            proc_create_data("rc_records",0x124,venc_proc_dir,&venc_rc_records_ops,NULL);
            proc_create_data("reg_records",0x124,venc_proc_dir,&venc_reg_records_ops,NULL);
        }
    }
    _user_count = _user_count + 1;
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

#define VENC_RC_RECORD_NUM  2048
#define VENC_REG_RECORD_NUM 500

void venc_sys_add_rc_record(void *handle, venc_rc_record *record)
{
    u32 *puVar1;
    u8 uVar2;
    u8 uVar3;
    u8 uVar4;
    u8 uVar5;
    venc_rc_record *pvVar6;
    int iVar7;
    u32 *puVar8;

    puVar8 = &record->skip_cnt;
    iVar7 = rc_record_pos_w + 1;
    pvVar6 = rc_records + rc_record_pos_w;
    rc_record_pos_w = iVar7;
    do
    {
        puVar1 = &record->frm_idx;
        uVar2 = record->type;
        uVar3 = record->actual_qp;
        uVar4 = record->enc_qp;
        uVar5 = (*((u8 *)(record) + 0x7));
        record = (venc_rc_record *)&record->actual_bits;
        pvVar6->frm_idx = *puVar1;
        pvVar6->type = uVar2;
        pvVar6->actual_qp = uVar3;
        pvVar6->enc_qp = uVar4;
        (*((u8 *)(pvVar6) + 0x7)) = uVar5;
        pvVar6 = (venc_rc_record *)&pvVar6->actual_bits;
    } while (record != (venc_rc_record *)puVar8);
    *(u32 *)pvVar6 = *(u32 *)record;
    if (rc_record_num < 0x800)
    {
        rc_record_num++;
    }
    if (0x7ff < iVar7)
    {
        rc_record_pos_w = 0;
    }
    if (rc_record_num == 0x800)
    {
        rc_record_pos_r = rc_record_pos_w;
    }
}

void venc_sys_add_reg_record(unsigned int reg_addr, short unsigned int value, unsigned char write)
{
    reg_records[reg_record_pos_w].reg_addr = reg_addr;
    reg_records[reg_record_pos_w].value = value;
    reg_records[reg_record_pos_w].write = write;
    reg_record_pos_w++;
    if (reg_record_num < VENC_REG_RECORD_NUM)
        reg_record_num++;
    if (reg_record_pos_w >= VENC_REG_RECORD_NUM)
        reg_record_pos_w = 0;
    if (reg_record_num == VENC_REG_RECORD_NUM)
        reg_record_pos_r = reg_record_pos_w;
}

